#include <VWClientCore/Look/Showroom.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

constexpr float kFrame = 1.0F / 90.0F;

DressingRoom::Look some_look() { return std::make_shared<const avatar::AvatarLook>(); }

/// How far off `to` is from where `from` looks, in radians.
float off_centre(const PlayerStance& from, float x, float z) {
    const auto towards = std::atan2(from.x - x, from.z - z);
    return std::remainder(towards - from.yaw, 2.0F * std::numbers::pi_v<float>);
}

TEST(ShowroomTest, TheFigureStandsTwoMetresAwayAndLooksAtThePlayer) {
    for (const float yaw : {0.0F, 1.0F, -2.5F}) {
        DressingRoom room;
        Showroom showroom{room};
        room.show(some_look());
        const PlayerStance player{.x = 1.0F, .z = -3.0F, .yaw = yaw};
        showroom.advance(player, kFrame);
        const auto figure = showroom.figure(RoomPlacement{});
        ASSERT_TRUE(figure);
        const auto& pose = figure->pose;
        EXPECT_NEAR(std::hypot(pose.offset.x() - player.x, pose.offset.z() - player.z), 2.0F, 1e-4F);
        EXPECT_NEAR(off_centre(player, pose.offset.x(), pose.offset.z()), 0.47F, 0.01F) << "to the left";
        EXPECT_NEAR(off_centre({pose.offset.x(), pose.offset.z(), pose.yaw}, player.x, player.z), 0.0F, 1e-4F);
    }
}

TEST(ShowroomTest, ItStaysWhereItIsWhilePlayersMoveAndComesAlongWhenAskedAgain) {
    DressingRoom room;
    Showroom showroom{room};
    EXPECT_FALSE(showroom.figure(RoomPlacement{}));
    room.show(some_look());
    showroom.advance(std::nullopt, kFrame);
    EXPECT_FALSE(showroom.figure(RoomPlacement{})) << "nobody knows yet where the player is";
    showroom.advance(PlayerStance{}, kFrame);
    const auto first = showroom.figure(RoomPlacement{})->pose.offset;
    const PlayerStance elsewhere{.x = 5.0F, .z = 0.0F};
    room.show(some_look());
    showroom.advance(elsewhere, kFrame);
    EXPECT_FLOAT_EQ(showroom.figure(RoomPlacement{})->pose.offset.x(), first.x());
    room.hide();
    showroom.advance(elsewhere, kFrame);
    EXPECT_FALSE(showroom.figure(RoomPlacement{}));
    room.show(some_look());
    showroom.advance(elsewhere, kFrame);
    EXPECT_NEAR(showroom.figure(RoomPlacement{})->pose.offset.x(), first.x() + 5.0F, 1e-4F);
}

TEST(ShowroomTest, ItTurnsSlowlyUntilAHandTurnsIt) {
    DressingRoom room;
    Showroom showroom{room};
    room.show(some_look());
    const auto angle_after = [&](float seconds) {
        for (float t = 0.0F; t < seconds; t += kFrame) {
            showroom.advance(PlayerStance{}, kFrame);
        }
        return showroom.figure(RoomPlacement{})->turned;
    };
    EXPECT_EQ(angle_after(2.0F), 0.0F) << "first the face";
    EXPECT_NEAR(angle_after(7.5F), 2.0F * std::numbers::pi_v<float> / 24.0F * 6.0F, 0.1F);
    const auto before = showroom.figure(RoomPlacement{})->turned;
    room.turn(-0.5F);
    EXPECT_NEAR(angle_after(3.0F), before - 0.5F, 1e-4F);
    EXPECT_GT(angle_after(8.0F), before - 0.4F);
}

}  // namespace
}  // namespace vw::client
