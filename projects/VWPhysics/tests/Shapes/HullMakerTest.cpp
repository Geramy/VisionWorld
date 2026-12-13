#include <VWPhysics/Shapes/HullMaker.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

namespace vw::physics {
namespace {

[[nodiscard]] std::vector<Real3> box_points(const Real3& half, const Real3& middle = {}) {
    std::vector<Real3> points;
    for (const float x : {-1.0F, 1.0F}) {
        for (const float y : {-1.0F, 1.0F}) {
            for (const float z : {-1.0F, 1.0F}) {
                points.push_back(middle + Real3{x * half.x, y * half.y, z * half.z});
            }
        }
    }
    return points;
}

TEST(HullMakerTest, ABoxHasTheMassOfABox) {
    auto points = box_points({0.5F, 1.0F, 2.0F}, {3.0F, -2.0F, 1.0F});
    points.push_back({3.1F, -2.2F, 1.3F});
    points.push_back(points.front());
    Hull hull;
    ASSERT_EQ(HullMaker::make(points, hull), Refusal::None);
    EXPECT_EQ(hull.corner_count, 8U);
    EXPECT_EQ(hull.side_count, 6U);
    EXPECT_EQ(hull.edge_count, 12U);
    EXPECT_EQ(hull.direction_count, 3U);
    EXPECT_NEAR(hull.cubic_metres, 8.0F, 1.0e-5F);
    EXPECT_NEAR((hull.middle - Real3{3.0F, -2.0F, 1.0F}).length(), 0.0F, 1.0e-5F);
    EXPECT_NEAR(hull.inertia.x, (1.0F + 4.0F) / 3.0F, 1.0e-5F);
    EXPECT_NEAR(hull.inertia.y, (0.25F + 4.0F) / 3.0F, 1.0e-5F);
    EXPECT_NEAR(hull.inertia.z, (0.25F + 1.0F) / 3.0F, 1.0e-5F);
    EXPECT_NEAR(hull.reach, std::sqrt(5.25F), 1.0e-5F);
}

TEST(HullMakerTest, ATurnedBoxFindsItsAxesAgain) {
    const auto turn = Turn{0.3F, -0.2F, 0.5F, 0.7F}.normalized();
    auto points = box_points({0.5F, 1.0F, 2.0F});
    for (auto& point : points) {
        point = turn.apply(point);
    }
    Hull hull;
    ASSERT_EQ(HullMaker::make(points, hull), Refusal::None);
    ASSERT_EQ(hull.side_count, 6U);
    // Every corner lies at the corner of a box along the axes it found, in some order.
    auto sizes = std::vector{hull.half.x, hull.half.y, hull.half.z};
    std::ranges::sort(sizes);
    EXPECT_NEAR(sizes[0], 0.5F, 1.0e-4F);
    EXPECT_NEAR(sizes[1], 1.0F, 1.0e-4F);
    EXPECT_NEAR(sizes[2], 2.0F, 1.0e-4F);
    // And turned back they are the points again.
    for (std::uint32_t i = 0; i < hull.corner_count; ++i) {
        const auto there = hull.middle + hull.turn.apply(hull.corners[i]);
        float nearest = 1.0F;
        for (const auto& point : points) {
            nearest = std::min(nearest, (point - there).length());
        }
        EXPECT_LT(nearest, 1.0e-4F);
    }
}

TEST(HullMakerTest, APyramidWithThreeSidesHasItsMiddleAQuarterUp) {
    const std::vector<Real3> points{{0.0F, 0.0F, 0.0F}, {3.0F, 0.0F, 0.0F}, {0.0F, 3.0F, 0.0F},
                                    {0.0F, 0.0F, 3.0F}};
    Hull hull;
    ASSERT_EQ(HullMaker::make(points, hull), Refusal::None);
    EXPECT_EQ(hull.side_count, 4U);
    EXPECT_EQ(hull.edge_count, 6U);
    EXPECT_NEAR(hull.cubic_metres, 4.5F, 1.0e-5F);
    EXPECT_NEAR((hull.middle - Real3{0.75F, 0.75F, 0.75F}).length(), 0.0F, 1.0e-5F);
    for (std::uint32_t i = 0; i < hull.side_count; ++i) {
        const auto& side = hull.sides[i];
        for (std::uint32_t k = 0; k < hull.corner_count; ++k) {
            const auto height = side.normal.dot(hull.corners[k] - hull.corners[side.corners[0]]);
            EXPECT_LT(height, 1.0e-4F);
        }
    }
}

TEST(HullMakerTest, RefusesWhatIsNoBody) {
    Hull hull;
    EXPECT_EQ(HullMaker::make({}, hull), Refusal::BadValue);
    const std::vector<Real3> flat{{0.0F, 0.0F, 0.0F}, {1.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F},
                                  {1.0F, 1.0F, 0.0F}, {0.5F, 2.0F, 0.0F}};
    EXPECT_NE(HullMaker::make(flat, hull), Refusal::None);
    auto broken = box_points({1.0F, 1.0F, 1.0F});
    broken[3].y = std::numeric_limits<float>::quiet_NaN();
    EXPECT_EQ(HullMaker::make(broken, hull), Refusal::BadValue);
    const std::vector<Real3> many(HullMaker::kMostPoints + 1);
    EXPECT_EQ(HullMaker::make(many, hull), Refusal::TooMany);
}

}  // namespace
}  // namespace vw::physics
