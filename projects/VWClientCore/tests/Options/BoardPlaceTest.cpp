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
    EXPECT_LT(yaw_of(place.hang(person_at(0), {2}, kHead, {})), -5.0F);
}

TEST(BoardPlaceTest, LeavesTheButtonsFree) {
    BoardPlace place;
    PlateCover hung;
    hung.add(button_at(-12));
    EXPECT_GT(yaw_of(place.hang(person_at(0), {2}, kHead, hung)), 5.0F);
}

TEST(BoardPlaceTest, StaysInsideTheView) {
    BoardPlace place;
    EXPECT_GT(yaw_of(place.hang(person_at(-35), {2}, kHead, {})), -35.0F);
}

TEST(BoardPlaceTest, ChangesSidesOnlyWhenItMust) {
    BoardPlace place;
    PlateCover hung;
    hung.add(button_at(-12));
    static_cast<void>(place.hang(person_at(0), {2}, kHead, hung));
    EXPECT_GT(yaw_of(place.hang(person_at(0), {2}, kHead, {})), 0.0F) << "now both are free";
    EXPECT_LT(yaw_of(place.hang(person_at(35), {2}, kHead, {})), 35.0F);
}

TEST(BoardPlaceTest, KeepsToAScreen) {
    const BoardFit fit{1.0F / 600.0F, BoardFit::Screen{kHead, {.side = 0.6F, .top = 0.4F, .bottom = -0.4F}}};
    for (const auto yaw : {-60.0F, -30.0F, 0.0F, 30.0F, 170.0F}) {
        BoardPlace place;
        const auto board = place.hang(person_at(yaw), {4}, kHead, {}, fit);
        const auto& panel = board.panel();
        EXPECT_FLOAT_EQ(panel.right.z(), 0.0F) << "parallel to the screen";
        EXPECT_FLOAT_EQ(panel.up.z(), 0.0F);
        const auto metres = -panel.centre.z();
        EXPECT_LE((std::abs(panel.centre.x()) + panel.right.x()) / metres, std::tan(0.6F) + 0.001F) << yaw;
        EXPECT_LE((std::abs(panel.centre.y() - kHead.y) + panel.up.y()) / metres, std::tan(0.4F) + 0.001F);
    }
}

}  // namespace
}  // namespace vw::client
