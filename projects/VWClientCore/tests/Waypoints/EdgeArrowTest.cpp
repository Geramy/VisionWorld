#include <VWClientCore/Waypoints/EdgeArrow.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

constexpr auto kDegree = HudSpots::kDegree;
constexpr auto kHalfTurn = std::numbers::pi_v<float>;

TEST(EdgeArrowTest, IsGoneWhileTheGoalIsInView) {
    EdgeArrow arrow;
    EXPECT_FALSE(arrow.update(0, 0));
    EXPECT_FALSE(arrow.update(27 * kDegree, 0));
    EXPECT_TRUE(arrow.update(29 * kDegree, 0));
    EXPECT_TRUE(arrow.update(27 * kDegree, 0));
    EXPECT_FALSE(arrow.update(23 * kDegree, 0));
}

TEST(EdgeArrowTest, PointsToTheShorterSide) {
    EdgeArrow left;
    const auto to_left = left.update(90 * kDegree, 0);
    ASSERT_TRUE(to_left);
    EXPECT_FLOAT_EQ(to_left->yaw, EdgeArrow::kSide);
    EXPECT_NEAR(std::abs(to_left->turn), kHalfTurn, 1e-5F);

    EdgeArrow right;
    const auto to_right = right.update(-90 * kDegree, 0);
    ASSERT_TRUE(to_right);
    EXPECT_FLOAT_EQ(to_right->yaw, -EdgeArrow::kSide);
    EXPECT_NEAR(to_right->turn, 0, 1e-5F);
}

TEST(EdgeArrowTest, StaysOnItsSideWhileTheGoalIsBehind) {
    EdgeArrow arrow;
    ASSERT_TRUE(arrow.update(178 * kDegree, 0));
    const auto past = arrow.update(-178 * kDegree, 0);
    ASSERT_TRUE(past);
    EXPECT_FLOAT_EQ(past->yaw, EdgeArrow::kSide);
    EXPECT_NEAR(std::abs(past->turn), kHalfTurn, 1e-5F);
    const auto nearer = arrow.update(-150 * kDegree, 0);
    ASSERT_TRUE(nearer);
    EXPECT_FLOAT_EQ(nearer->yaw, -EdgeArrow::kSide);
}

TEST(EdgeArrowTest, PointsUpFromBelowTheUpperPartOfTheView) {
    EdgeArrow arrow;
    const auto look = arrow.update(0, 60 * kDegree);
    ASSERT_TRUE(look);
    EXPECT_FLOAT_EQ(look->pitch, EdgeArrow::kTop);
    EXPECT_NEAR(look->turn, kHalfTurn / 2, 1e-5F);
}

}  // namespace
}  // namespace vw::client
