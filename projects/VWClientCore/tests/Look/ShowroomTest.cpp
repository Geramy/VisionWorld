#include <VWClientCore/Body/BodyMath.hpp>
#include <VWClientCore/Look/Showroom.hpp>

#include <gtest/gtest.h>

#include <algorithm>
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

TEST(ShowroomTest, ItSwingsWithItsFaceInSightUntilAHandTurnsIt) {
    DressingRoom room;
    Showroom showroom{room};
    room.show(some_look());
    auto least = 1.0F;
    auto most = -1.0F;
    const auto wait = [&](float seconds) {
        for (float t = 0.0F; t < seconds; t += kFrame) {
            showroom.advance(PlayerStance{}, kFrame);
            const auto turned = showroom.figure(RoomPlacement{})->turned;
            least = std::min(least, turned);
            most = std::max(most, turned);
        }
        return showroom.figure(RoomPlacement{})->turned;
    };
    EXPECT_NEAR(wait(kFrame), body::degrees(35.0F), 0.01F) << "half turned to the player";
    wait(30.0F);
    EXPECT_NEAR(least, body::degrees(-35.0F), 0.01F);
    EXPECT_NEAR(most, body::degrees(35.0F), 0.01F);
    const auto before = showroom.figure(RoomPlacement{})->turned;
    room.turn(-2.0F);
    EXPECT_NEAR(wait(20.0F), before - 2.0F, 1e-4F) << "it stays as the player leaves it";
}

TEST(ShowroomTest, WithoutASwingItLooksAtThePlayer) {
    Turntable table{0.0F};
    table.advance(5.0F);
    EXPECT_EQ(table.angle(), 0.0F);
    table.turn(0.5F);
    table.advance(5.0F);
    EXPECT_EQ(table.angle(), 0.5F);
}

}  // namespace
}  // namespace vw::client
