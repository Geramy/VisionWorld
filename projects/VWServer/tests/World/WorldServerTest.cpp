#include "TwoInAWorld.hpp"

#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>

namespace vw::server {
namespace {

using namespace std::chrono_literals;

class WorldServerTest : public TwoInAWorld {};

TEST_F(WorldServerTest, PlayersSeeEachOtherJoinAndMove) {
    join_both();
    EXPECT_NE(ada_.player, grace_.player);
    EXPECT_EQ(ada_.names.at(grace_.player), "Grace");
    EXPECT_EQ(grace_.names.at(ada_.player), "Ada");

    ada_.send(move(1, 1.5F));
    step();
    const auto& seen = grace_.avatars.at(ada_.player);
    EXPECT_FLOAT_EQ(offset_between(rules_.spawn, seen.position()).x(), 1.5F);
    EXPECT_EQ(seen.sequence(), 1U);
}

TEST_F(WorldServerTest, PlayersStartOnTheGroundAndCanAskWhereItIs) {
    join_both();
    const auto start = ada_.avatars.at(ada_.player).position();
    ASSERT_FALSE(ada_.land.height_at(start)) << "nobody waits for land in a step";
    work_out_land(start);
    step();
    ASSERT_TRUE(ada_.land.height_at(start));
    EXPECT_EQ(start.local().y(), *ada_.land.height_at(start));
    EXPECT_EQ(start.local().y(), world_.land().height_at(start));
}

TEST_F(WorldServerTest, EveryoneHearsAboutTheSkyOnceAndWhenItChanges) {
    join_both();
    for (int i = 0; i < 100; ++i) {
        step();
    }
    EXPECT_EQ(ada_.skies, 1);
    world_.weather().turn_to({.cover = 1.0F}, 2);
    for (int i = 0; i < 100; ++i) {
        step();
    }
    EXPECT_EQ(ada_.skies, 3);
    EXPECT_EQ(grace_.skies, 3);
}

TEST_F(WorldServerTest, NobodySeesAnImpossibleMove) {
    join_both();
    ada_.send(move(1, 900.0F));
    step();
    EXPECT_FLOAT_EQ(offset_between(rules_.spawn, grace_.avatars.at(ada_.player).position()).x(), 0.0F);
    EXPECT_EQ(ada_.avatars.at(ada_.player).sequence(), 0U);
}

TEST_F(WorldServerTest, OthersAreToldWhenAPlayerLeaves) {
    join_both();
    ada_.send(packets::VWLeavePacket{});
    wait_for_news();
    EXPECT_EQ(world_.player_count(), 1U);
    EXPECT_TRUE(grace_.names.empty());
    EXPECT_FALSE(grace_.avatars.contains(ada_.player));
}

TEST_F(WorldServerTest, RemovesAPlayerWhoGoesSilent) {
    join_both();
    for (std::uint32_t i = 1; i <= 16; ++i) {
        grace_.send(move(i, 0));
        step(1s);
    }
    EXPECT_EQ(world_.player_count(), 1U);
    EXPECT_FALSE(grace_.avatars.contains(ada_.player));
}

TEST_F(WorldServerTest, TellsOtherVersionsWhyTheyCannotJoin) {
    ada_.send(packets::VWHelloPacket{kProtocolVersion - 1, "Old"});
    grace_.send(packets::VWHelloPacket{kProtocolVersion + 1, "New"});
    step();
    EXPECT_EQ(world_.player_count(), 0U);
    EXPECT_EQ(ada_.needed_version, kProtocolVersion);
    EXPECT_EQ(grace_.needed_version, kProtocolVersion);
}

TEST_F(WorldServerTest, IgnoresPeersWhoHaveNotJoined) {
    grace_.send(move(1, 0));
    step();
    EXPECT_EQ(world_.player_count(), 0U);
}

TEST_F(WorldServerTest, JoiningTwiceKeepsOneSession) {
    join_both();
    ada_.send(packets::VWHelloPacket{kProtocolVersion, "Ada again"});
    step();
    EXPECT_EQ(world_.player_count(), 2U);
}

}  // namespace
}  // namespace vw::server
