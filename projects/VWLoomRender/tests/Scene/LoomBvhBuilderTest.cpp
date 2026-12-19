#include <VWLoomRender/Backend/LoomWorldRenderer.hpp>
#include <VWLoomRender/Scene/LoomAmdBvh4.hpp>
#include <VWLoomRender/Scene/LoomBvhBuilder.hpp>
#include <VWLoomRender/Scene/LoomSmoothNormals.hpp>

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

TEST(LoomBvhBuilderTest, AlignedBoxFlagShadowTlasAndQuantizedBvhAreConservative) {
    const auto box = LoomBvhBuilder::build_primitive_blas(things::Shape::Box, 0);
    BlasHandle bh{0, static_cast<std::int32_t>(box.nodes.size()), 0, static_cast<std::int32_t>(box.tris.size()), box.lo, box.hi};

    // 0: flat ground plaza slab (aligned, should be skipped by shadow TLAS)
    // 1: upright axis-aligned building (aligned, kept by shadow TLAS)
    // 2: 45-degree rotated box (NOT aligned, kept by shadow TLAS)
    std::vector<LoomInstance> insts(3);
    std::vector<std::array<float, 3>> wlo(3), whi(3);
    InstanceSpec s0{bh, {0.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 0.0F, 1.0F}, {40.0F, 0.1F, 40.0F}, {}, true, LoomPrimitives::kFlagAnalyticBox};
    InstanceSpec s1{bh, {5.0F, 4.0F, -10.0F}, {0.0F, 0.7071068F, 0.0F, 0.7071068F}, {4.0F, 8.0F, 4.0F}, {}, true, LoomPrimitives::kFlagAnalyticBox};
    InstanceSpec s2{bh, {-4.0F, 2.0F, -8.0F}, {0.0F, 0.3826834F, 0.0F, 0.9238795F}, {2.0F, 4.0F, 2.0F}, {}, true, LoomPrimitives::kFlagAnalyticBox};
    LoomBvhBuilder::pack_instance(s0, insts[0], wlo[0], whi[0]);
    LoomBvhBuilder::pack_instance(s1, insts[1], wlo[1], whi[1]);
    LoomBvhBuilder::pack_instance(s2, insts[2], wlo[2], whi[2]);

    EXPECT_NE(insts[0].flags & LoomPrimitives::kFlagAlignedBox, 0U);
    EXPECT_NE(insts[1].flags & LoomPrimitives::kFlagAlignedBox, 0U);  // 90 deg Y is still axis-aligned!
    EXPECT_EQ(insts[2].flags & LoomPrimitives::kFlagAlignedBox, 0U);  // 45 deg Y must NOT use aligned fast-path!

    std::vector<ThreadedNode> tlas, sh_tlas;
    LoomBvhBuilder::build_tlas(insts, wlo, whi, tlas, {0.0F, 1.6F, 0.0F});
    LoomQuantizedBvh::build_shadow_tlas(insts, wlo, whi, {0.5F, 0.7F, 0.5F}, 0.0F, sh_tlas);
    // Flat plaza slab excluded -> only 2 shadow casters -> 3 nodes (1 root + 2 leaves)!
    EXPECT_EQ(sh_tlas.size(), 3U);

    std::vector<QuantizedNode> qnodes;
    std::array<float, 4> qorig{}, qscale{};
    ASSERT_TRUE(LoomQuantizedBvh::quantize(tlas, qnodes, qorig, qscale));
    ASSERT_EQ(qnodes.size(), tlas.size());
    for (std::size_t i = 0U; i < tlas.size(); ++i) {
        const float qlx = qorig[0] + static_cast<float>(qnodes[i].qlo_xy & 0xFFFFU) * qscale[0];
        const float qhx = qorig[0] + static_cast<float>(qnodes[i].qlo_z_qhi_x >> 16U) * qscale[0];
        EXPECT_LE(qlx, tlas[i].lo_miss[0] + 1.0e-4F);
        EXPECT_GE(qhx, tlas[i].hi_leaf[0] - 1.0e-4F);
    }
}

TEST(LoomBvhBuilderTest, BuildsAmdHwBvh4BlasAndTlasWithValidNodePointers) {
    const auto box = LoomBvhBuilder::build_primitive_blas(things::Shape::Box, 0);
    std::vector<std::uint8_t> blas_bytes;
    const std::uint32_t blas_root =
        LoomAmdBvh4::append_blas(box.nodes, box.tris, blas_bytes);
    EXPECT_EQ(blas_root & 7U, LoomAmdBvh4::kNodeTypeBox16);
    EXPECT_FALSE(blas_bytes.empty());

    // Verify leaf triangle nodes carry exact id = 9u and valid global triangle index in [0, 12).
    std::size_t tri_nodes = 0U;
    for (std::size_t off = 0U; off + sizeof(AmdTriNode) <= blas_bytes.size(); off += 64U) {
        AmdTriNode tn{};
        std::memcpy(&tn, blas_bytes.data() + off, sizeof(tn));
        if (tn.id == 9U && tn.geom_flags == 0U && tn.pad1 == 0U && tn.triangle_id < box.tris.size()) {
            ++tri_nodes;
        }
    }
    EXPECT_EQ(tri_nodes, box.tris.size());

    // Single-instance TLAS must always place a valid Box32 root at byte offset 0 (node_ptr == 5).
    BlasHandle bh{0, static_cast<std::int32_t>(box.nodes.size()), 0, static_cast<std::int32_t>(box.tris.size()), box.lo, box.hi};
    std::vector<LoomInstance> insts(1);
    std::vector<std::array<float, 3>> wlo(1), whi(1);
    InstanceSpec s0{bh, {0.0F, 1.0F, -4.0F}, {0.0F, 0.0F, 0.0F, 1.0F}, {2.0F, 2.0F, 2.0F}, {}, true, 0U};
    LoomBvhBuilder::pack_instance(s0, insts[0], wlo[0], whi[0]);
    std::vector<ThreadedNode> tlas;
    LoomBvhBuilder::build_tlas(insts, wlo, whi, tlas, {0.0F, 1.6F, 0.0F});

    std::vector<std::uint8_t> tlas_bytes;
    const std::uint32_t tlas_root = LoomAmdBvh4::append_tlas(tlas, tlas_bytes);
    EXPECT_EQ(tlas_root, LoomAmdBvh4::kNodeTypeBox32);
    ASSERT_EQ(tlas_bytes.size(), sizeof(AmdBox32Node));
    AmdBox32Node root_box{};
    std::memcpy(&root_box, tlas_bytes.data(), sizeof(root_box));
    EXPECT_EQ(root_box.children[0], LoomAmdBvh4::kLeafInstFlag | 0U);
    EXPECT_EQ(root_box.children[1], LoomAmdBvh4::kInvalidNode);
}

TEST(LoomBvhBuilderTest, SmoothNormalsPackOctAndRespectCreaseAngle) {
    const std::vector<physics::Real3> pts{
        {0, 0, 0}, {1, 0, 0}, {0, 0, 1}, {1, 0, 1},
        {1.866F, 0.5F, 0}, {1.866F, 0.5F, 1},
        {0, 1, 0}, {0, 1, 1},
    };
    const std::vector<std::uint32_t> idx{
        0, 2, 1, 1, 2, 3,
        1, 3, 4, 4, 3, 5,
        0, 6, 2, 2, 6, 7,
    };
    const auto sn = LoomSmoothNormals::compute(pts, idx);
    ASSERT_EQ(sn.size(), 6U);
    EXPECT_EQ(sn[1].flags, 1U);  // 30-deg bend (< 56.6 deg crease -> smoothed)
    EXPECT_EQ(sn[2].flags, 1U);
    EXPECT_EQ(sn[4].flags, 0U);  // 90-deg corner (> 56.6 deg crease -> sharp)
    EXPECT_EQ(sn[5].flags, 0U);
}

}  // namespace
}  // namespace vw::loom_render
