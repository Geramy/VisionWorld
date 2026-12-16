#include <VWLoomRender/Backend/LoomWorldRenderer.hpp>
#include <VWLoomRender/Scene/LoomBvhBuilder.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace vw::loom_render {
namespace {

TEST(LoomBvhBuilderTest, BuildsThreadedPrimitiveBlasAndBalancedTlas) {
    const auto box = LoomBvhBuilder::build_primitive_blas(things::Shape::Box, 0);
    ASSERT_FALSE(box.nodes.empty());
    EXPECT_EQ(box.tris.size(), 12U);
    EXPECT_NEAR(box.lo[0], -0.5F, 1.0e-4F);
    EXPECT_NEAR(box.hi[0], 0.5F, 1.0e-4F);

    BlasHandle h{};
    h.node_offset = 0;
    h.node_count = static_cast<std::int32_t>(box.nodes.size());
    h.tri_offset = 0;
    h.tri_count = static_cast<std::int32_t>(box.tris.size());
    h.lo = box.lo;
    h.hi = box.hi;

    // Place 5 rotated/scaled instances across the scene -> TLAS must bound all of them.
    std::vector<LoomInstance> insts(5);
    std::vector<std::array<float, 3>> wlo(5), whi(5);
    for (int i = 0; i < 5; ++i) {
        InstanceSpec spec{};
        spec.blas = h;
        spec.position = {static_cast<float>(i) * 4.0F, 1.5F, -static_cast<float>(i) * 2.0F};
        spec.scale = {2.0F, 3.0F, 2.0F};
        LoomBvhBuilder::pack_instance(spec, insts[static_cast<std::size_t>(i)],
                                      wlo[static_cast<std::size_t>(i)], whi[static_cast<std::size_t>(i)]);
    }
    std::vector<ThreadedNode> tlas;
    LoomBvhBuilder::build_tlas(insts, wlo, whi, tlas);
    ASSERT_FALSE(tlas.empty());
    // Root TLAS node must cover x in [-1, 17], y in [0, 3], z in [-9, 1].
    EXPECT_NEAR(tlas[0].lo_miss[0], -1.0F, 1.0e-3F);
    EXPECT_NEAR(tlas[0].hi_leaf[0], 17.0F, 1.0e-3F);
    EXPECT_NEAR(tlas[0].lo_miss[1], 0.0F, 1.0e-3F);
    EXPECT_NEAR(tlas[0].hi_leaf[1], 3.0F, 1.0e-3F);
    // Root miss pointer must be -1, and passing a focus near x=16 must place the x=16 subtree FIRST (node 1).
    std::int32_t root_miss = 0;
    std::memcpy(&root_miss, &tlas[0].lo_miss[3], sizeof(root_miss));
    EXPECT_EQ(root_miss, -1);

    std::vector<LoomInstance> insts2(5);
    for (int i = 0; i < 5; ++i) {
        InstanceSpec spec{};
        spec.blas = h;
        spec.position = {static_cast<float>(i) * 4.0F, 1.5F, -static_cast<float>(i) * 2.0F};
        spec.scale = {2.0F, 3.0F, 2.0F};
        LoomBvhBuilder::pack_instance(spec, insts2[static_cast<std::size_t>(i)],
                                      wlo[static_cast<std::size_t>(i)], whi[static_cast<std::size_t>(i)]);
    }
    std::vector<ThreadedNode> tlas_far_focus;
    LoomBvhBuilder::build_tlas(insts2, wlo, whi, tlas_far_focus, {16.0F, 1.5F, -8.0F});
    ASSERT_GT(tlas_far_focus.size(), 2U);
    // Node 1 (left/first child) must now be the high-X side containing x=16!
    EXPECT_GE(tlas_far_focus[1].hi_leaf[0], 16.0F);
}

TEST(LoomBvhBuilderTest, SpherePrimitiveBlasHasValidTriangles) {
    const auto ball = LoomBvhBuilder::build_primitive_blas(things::Shape::Ball, 100);
    ASSERT_FALSE(ball.nodes.empty());
    EXPECT_GT(ball.tris.size(), 100U);
    EXPECT_NEAR(ball.lo[1], -0.5F, 1.0e-3F);
    EXPECT_NEAR(ball.hi[1], 0.5F, 1.0e-3F);
}

TEST(LoomBvhBuilderTest, AllPrimitiveShapesBuildValidBlasAndSmoothFlags) {
    for (const auto& facts : things::kShapes) {
        const auto blas = LoomBvhBuilder::build_primitive_blas(facts.shape, 0);
        ASSERT_FALSE(blas.nodes.empty()) << facts.name;
        ASSERT_FALSE(blas.tris.empty()) << facts.name;
        EXPECT_NEAR(blas.lo[1], -0.5F, 1.0e-2F) << facts.name;
        EXPECT_NEAR(blas.hi[1], 0.5F, 1.0e-2F) << facts.name;
    }
    EXPECT_EQ(LoomPrimitives::smooth_flag_for(things::Shape::Ball), LoomPrimitives::kFlagSmoothBall);
    EXPECT_EQ(LoomPrimitives::smooth_flag_for(things::Shape::Cylinder), LoomPrimitives::kFlagSmoothCylinder);
    EXPECT_EQ(LoomPrimitives::smooth_flag_for(things::Shape::Cone), LoomPrimitives::kFlagSmoothCone);
    EXPECT_EQ(LoomPrimitives::smooth_flag_for(things::Shape::Box), LoomPrimitives::kFlagAnalyticBox);
    EXPECT_EQ(LoomPrimitives::smooth_flag_for(things::Shape::Ramp), 0U);
}

}  // namespace
}  // namespace vw::loom_render
