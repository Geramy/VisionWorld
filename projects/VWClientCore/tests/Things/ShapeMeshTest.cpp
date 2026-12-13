#include <VWClientCore/Things/ShapeMesh.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

using avatar::Vector3;
using things::Shape;

/// The space inside, which is above 0 only when the triangles look outwards.
float space_in(const ShapeMesh& mesh) {
    float space = 0.0F;
    const auto& corners = mesh.corners();
    for (std::size_t i = 0; i < corners.size(); i += 3) {
        const auto& a = mesh.points()[corners[i]].place;
        const auto& b = mesh.points()[corners[i + 1]].place;
        const auto& c = mesh.points()[corners[i + 2]].place;
        space += a.x * (b.y * c.z - b.z * c.y) + a.y * (b.z * c.x - b.x * c.z) +
                 a.z * (b.x * c.y - b.y * c.x);
    }
    return space / 6.0F;
}

TEST(ShapeMeshTest, IsWhatTheRulesCount) {
    for (const auto& facts : things::kShapes) {
        const ShapeMesh mesh{facts.shape, 0};
        EXPECT_EQ(mesh.corners().size(), 3 * facts.triangles) << facts.name;
        EXPECT_NEAR(space_in(mesh), facts.filled, 0.02F * facts.filled) << facts.name;
        for (const auto& point : mesh.points()) {
            const auto& [place, normal] = point;
            EXPECT_LE(std::max({std::abs(place.x), std::abs(place.y), std::abs(place.z)}), 0.5001F);
            EXPECT_NEAR(std::hypot(normal.x, normal.y, normal.z), 1.0F, 1e-4F) << facts.name;
        }
    }
}

TEST(ShapeMeshTest, GetsCoarserFarAway) {
    for (std::size_t level = 1; level < ShapeMesh::kLevels; ++level) {
        const auto before = ShapeMesh{Shape::Ball, level - 1}.corners().size();
        EXPECT_LT(ShapeMesh(Shape::Ball, level).corners().size(), before / 3);
        EXPECT_GT(space_in(ShapeMesh{Shape::Ball, level}), 0.3F);
    }
}

TEST(ShapeMeshTest, IsMetWhereItIsEntered) {
    const Vector3 from{0.0F, 0.0F, 3.0F};
    EXPECT_NEAR(*ShapeMesh(Shape::Box, 0).meet(from, {0.0F, 0.0F, -1.0F}), 2.5F, 1e-4F);
    EXPECT_NEAR(*ShapeMesh(Shape::Ball, 0).meet(from, {0.0F, 0.0F, -2.0F}), 1.25F, 0.01F);
    EXPECT_FALSE(ShapeMesh(Shape::Ball, 0).meet({0.45F, 0.45F, 3.0F}, {0.0F, 0.0F, -1.0F}));
    EXPECT_TRUE(ShapeMesh(Shape::Box, 0).meet({0.45F, 0.45F, 3.0F}, {0.0F, 0.0F, -1.0F}));
    EXPECT_FALSE(ShapeMesh(Shape::Box, 0).meet(from, {0.0F, 0.0F, 1.0F})) << "it is behind";
    EXPECT_NEAR(*ShapeMesh(Shape::Ramp, 0).meet({0.0F, 3.0F, 0.25F}, {0.0F, -1.0F, 0.0F}), 2.75F,
                1e-4F);
    EXPECT_FALSE(ShapeMesh(Shape::Cone, 0).meet({0.3F, 0.3F, 3.0F}, {0.0F, 0.0F, -1.0F}));
}

}  // namespace
}  // namespace vw::client
