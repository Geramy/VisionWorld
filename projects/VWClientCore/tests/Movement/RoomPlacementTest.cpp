#include <VWClientCore/Movement/RoomPlacement.hpp>

#include <gtest/gtest.h>

#include <numbers>

namespace vw::client {
namespace {

constexpr float kQuarterTurn = std::numbers::pi_v<float> / 2;

TEST(RoomPlacementTest, TurningKeepsThePlayerInPlace) {
    RoomPlacement room;
    room.move_by(10, 20);
    const PlayerStance in_room{1, -2, 0.25F};
    room.turn_about(in_room, kQuarterTurn);

    const auto player = room.to_world(in_room);
    EXPECT_NEAR(player.x, 11.0F, 1e-4F);
    EXPECT_NEAR(player.z, 18.0F, 1e-4F);
    EXPECT_NEAR(player.yaw, kQuarterTurn + 0.25F, 1e-4F);

    // A step forwards in the room now goes towards -x in the world.
    const auto stepped = room.to_world({1, -3, 0.25F});
    EXPECT_NEAR(stepped.x, 10.0F, 1e-4F);
    EXPECT_NEAR(stepped.z, 18.0F, 1e-4F);
}

TEST(RoomPlacementTest, FindsThingsOfTheWorldInTheRoom) {
    RoomPlacement room;
    room.move_by(10, 20);
    room.turn_about({1, -2, 0}, kQuarterTurn / 3);
    room.set_height(5);
    const auto place = room.to_world({3, 4, 0});
    const auto in_room = room.to_room({place.x, 7, place.z});
    EXPECT_NEAR(in_room.x(), 3.0F, 1e-4F);
    EXPECT_NEAR(in_room.y(), 2.0F, 1e-4F);
    EXPECT_NEAR(in_room.z(), 4.0F, 1e-4F);
}

TEST(RoomPlacementTest, PutsThePlayerWhereverTheyStandInTheRoom) {
    RoomPlacement room;
    room.turn_about({}, 1.0F);
    const PlayerStance in_room{3, 1, 0};
    room.put(in_room, -5, 6);
    EXPECT_NEAR(room.to_world(in_room).x, -5.0F, 1e-4F);
    EXPECT_NEAR(room.to_world(in_room).z, 6.0F, 1e-4F);
}

}  // namespace
}  // namespace vw::client
