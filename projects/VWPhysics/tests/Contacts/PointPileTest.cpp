#include <VWPhysics/Contacts/PointPile.hpp>

#include <gtest/gtest.h>

#include <cstdint>

namespace vw::physics {
namespace {

[[nodiscard]] Manifold reduced(const PointPile& points) {
    Manifold manifold;
    manifold.normal = {0.0F, 1.0F, 0.0F};
    points.reduce_into(manifold);
    return manifold;
}

TEST(PointPileTest, KeepsOneOfManyInOnePlace) {
    // A ball over a corner of the land touches every triangle and edge around it there.
    PointPile points;
    for (std::uint32_t mark = 1; mark <= 6; ++mark) {
        points.add({0.0F, -0.5F, 0.0F}, 0.001F, mark);
    }
    EXPECT_EQ(reduced(points).count, 1U);
}

TEST(PointPileTest, KeepsTheEndsOfARow) {
    PointPile points;
    for (std::uint32_t mark = 0; mark < 6; ++mark) {
        points.add({static_cast<float>(mark), 0.0F, 0.0F}, 0.0F, mark);
    }
    const auto manifold = reduced(points);
    ASSERT_EQ(manifold.count, 2U);
    EXPECT_EQ(manifold.points[0].arm.x, 0.0F);
    EXPECT_EQ(manifold.points[1].arm.x, 5.0F);
}

TEST(PointPileTest, KeepsTheCornersOfASquare) {
    PointPile points;
    std::uint32_t mark = 0;
    for (int x = 0; x < 3; ++x) {
        for (int z = 0; z < 3; ++z) {
            points.add({static_cast<float>(x), 0.0F, static_cast<float>(z)}, 0.0F, mark++);
        }
    }
    const auto manifold = reduced(points);
    ASSERT_EQ(manifold.count, 4U);
    for (const auto& point : manifold.points) {
        EXPECT_NE(point.arm.x, 1.0F);
        EXPECT_NE(point.arm.z, 1.0F);
    }
}

}  // namespace
}  // namespace vw::physics
