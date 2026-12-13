#include <VWClientCore/Options/BoardPlace.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

constexpr float kDegree = std::numbers::pi_v<float> / 180.0F;
constexpr HeadPose kHead{.y = 1.6F};

/// Yaw grows to the left.
wire::Vec3 towards(float yaw_degrees) {
    return {-std::sin(yaw_degrees * kDegree), 0.0F, -std::cos(yaw_degrees * kDegree)};
}

BoardPlace::Thing person_at(float yaw_degrees) {
    return {.look = {{0.0F, kHead.y, 0.0F}, towards(yaw_degrees)},
            .metres_away = 8.0F,
            .half_width = 0.35F};
}

RoundTarget button_at(float yaw_degrees) {
    const auto way = towards(yaw_degrees);
    return {.centre = {way.x(), kHead.y, way.z()}, .right = {0.03F, 0, 0}, .up = {0, 0.03F, 0}};
}

/// In degrees to the left.
float yaw_of(const OptionBoard& board) {
    const auto& centre = board.panel().centre;
    return std::atan2(-centre.x(), -centre.z()) / kDegree;
}

TEST(BoardPlaceTest, HangsOnTheRightWhenAllIsFree) {
    BoardPlace place;
    EXPECT_LT(yaw_of(place.hang(person_at(0), 2, kHead, {})), -5.0F);
}

TEST(BoardPlaceTest, LeavesTheButtonsFree) {
    BoardPlace place;
    PlateCover hung;
    hung.add(button_at(-12));
    EXPECT_GT(yaw_of(place.hang(person_at(0), 2, kHead, hung)), 5.0F);
}

TEST(BoardPlaceTest, StaysInsideTheView) {
    BoardPlace place;
    EXPECT_GT(yaw_of(place.hang(person_at(-35), 2, kHead, {})), -35.0F);
}

TEST(BoardPlaceTest, ChangesSidesOnlyWhenItMust) {
    BoardPlace place;
    PlateCover hung;
    hung.add(button_at(-12));
    static_cast<void>(place.hang(person_at(0), 2, kHead, hung));
    EXPECT_GT(yaw_of(place.hang(person_at(0), 2, kHead, {})), 0.0F) << "now both are free";
    EXPECT_LT(yaw_of(place.hang(person_at(35), 2, kHead, {})), 35.0F);
}

}  // namespace
}  // namespace vw::client
