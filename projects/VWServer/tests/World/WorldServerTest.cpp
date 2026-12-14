#include "TwoInAWorld.hpp"

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Movement/JumpArc.hpp>
#include <VWShared/Packets/Session/VWCompanionRequestPacket.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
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
    EXPECT_NEAR(offset_between(rules_.spawn, seen.position()).x(), 1.5F, 0.001F);
    EXPECT_EQ(seen.sequence(), 1U);
}

TEST_F(WorldServerTest, AnotherPlayerSeesTheWholeExtraJumpDespiteLostAndReorderedMoves) {
    join_both();
    const auto start = ada_.avatars.at(ada_.player).position();
    work_out_land(start);
    constexpr float seconds_per_frame = 0.033F;
    constexpr std::uint32_t second_at = 12;
    const auto top_of_first = JumpArc::height_at(seconds_per_frame * static_cast<float>(second_at), 1.0F);
    auto highest = 0.0F;
    for (std::uint32_t frame = 1; frame <= 52; ++frame) {
        const auto extra_frames = frame > second_at ? frame - second_at : 0;
        const auto time = seconds_per_frame * static_cast<float>(frame);
        const auto extra_time = seconds_per_frame * static_cast<float>(extra_frames);
        const auto height = extra_frames > 0
                                ? std::max(0.0F, top_of_first + JumpArc::height_at(extra_time, 1.0F))
                                : JumpArc::height_at(time, 1.0F);
        const wire::Move next{frame, frame * 33, at_height(start, height_of(start) + height), {}, 0};
        if (extra_frames > 0 && height > 0.0F) {
            if (extra_frames > 2) {
                ada_.send(packets::VWSecondJumpMovePacket{next, static_cast<std::uint16_t>(second_at * 33),
                                                        static_cast<std::uint16_t>(extra_frames * 33)});
                // The first copies arrive late, after the new sequence.
                ada_.send(packets::VWSecondJumpMovePacket{{frame - 1, frame * 33, start, {}, 0}, 396, 0});
                ada_.send(packets::VWSecondJumpMovePacket{{frame, frame * 33, start, {}, 0}, 396, 0});
            }
        } else {
            ada_.send(packets::VWMovePacket{next});
        }
        step();
        if (extra_frames == 1 || extra_frames == 2) {
            continue;
        }
        ASSERT_EQ(ada_.avatars.at(ada_.player).sequence(), frame) << frame;
        if (extra_frames > 2 && height > 0.75F) {
            const auto seen = grace_.avatars.at(ada_.player);
            EXPECT_NEAR(height_of(seen.position()) - height_of(start), height, 0.002F);
            highest = std::max(highest, height_of(seen.position()) - height_of(start));
        }
    }
    EXPECT_NEAR(highest, top_of_first + JumpArc::height(1.0F), 0.02F);
    EXPECT_NEAR(height_of(grace_.avatars.at(ada_.player).position()), height_of(start), 0.002F);
}

TEST_F(WorldServerTest, ExtraJumpArrivesWhenEarlyFirstArcPacketsAreMissing) {
    join_both();
    const auto start = ada_.avatars.at(ada_.player).position();
    work_out_land(start);
    ada_.send(packets::VWMovePacket{{1, 0, start, {}, 0}});
    step();
    step(66ms);
    const auto height = JumpArc::height_at(0.066F, 1.0F) + JumpArc::height_at(0.033F, 1.0F);
    const auto lifted = at_height(start, height_of(start) + height);
    ada_.send(packets::VWSecondJumpMovePacket{{4, 99, lifted, {}, 0}, 66, 33});
    step();
    EXPECT_EQ(ada_.avatars.at(ada_.player).sequence(), 4U);
    EXPECT_NEAR(height_of(grace_.avatars.at(ada_.player).position()) - height_of(start), height, 0.002F);
}

TEST_F(WorldServerTest, PlayersStartOnTheGroundAndCanAskWhereItIs) {
    join_both();
    step();
    const auto start = ada_.avatars.at(ada_.player).position();
    ASSERT_TRUE(ada_.land.height_at(start));
    EXPECT_EQ(height_of(start), *ada_.land.height_at(start));
    EXPECT_EQ(height_of(start), world_.land().height_at(start));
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

TEST_F(WorldServerTest, OnlyTheCreatorCanDismissAStationaryCompanion) {
    join_both();
    const auto owner = ada_.avatars.at(ada_.player).position();
    work_out_land(owner);
    constexpr float yaw = 1.0F;
    ada_.send(packets::VWMovePacket{{1, 0, owner, {}, yaw}});
    step();
    ASSERT_FLOAT_EQ(ada_.avatars.at(ada_.player).yaw(), yaw);
    ada_.send(packets::VWCompanionRequestPacket{true});
    wait_for_news();
    const auto found = std::ranges::find_if(grace_.names, [](const auto& name) {
        return name.second == "Lemon Bot";
    });
    ASSERT_NE(found, grace_.names.end());
    const auto bot = found->first;
    EXPECT_EQ(ada_.names.at(bot), "Lemon Bot");
    EXPECT_EQ(ada_.companions.at(bot), CompanionRole::Own);
    EXPECT_EQ(grace_.companions.at(bot), CompanionRole::Other);
    EXPECT_EQ(world_.player_count(), 2U);
    const auto placed = grace_.avatars.at(bot).position();
    const auto delta = offset_between(owner, placed);
    const float forward = -delta.x() * std::sin(yaw) - delta.z() * std::cos(yaw);
    const float side = delta.x() * std::cos(yaw) - delta.z() * std::sin(yaw);
    EXPECT_NEAR(forward, 2.5F, 0.05F);
    EXPECT_NEAR(side, 0.0F, 0.05F);
    EXPECT_GT(std::hypot(delta.x(), delta.z()), 1.0F);
    EXPECT_LT(std::hypot(delta.x(), delta.z()), 10.0F);
    // WorldPosition rounds coordinates, as with ordinary player arrival.
    EXPECT_NEAR(height_of(placed), world_.land().height_at(placed), 0.001F);

    grace_.send(packets::VWCompanionRequestPacket{false});
    ada_.send(packets::VWCompanionRequestPacket{true});
    wait_for_news();
    EXPECT_EQ(grace_.names.size(), 2U);
    EXPECT_FLOAT_EQ(offset_between(placed, grace_.avatars.at(bot).position()).x(), 0.0F);
    EXPECT_FLOAT_EQ(offset_between(placed, grace_.avatars.at(bot).position()).z(), 0.0F);

    ada_.send(packets::VWCompanionRequestPacket{false});
    wait_for_news();
    EXPECT_FALSE(ada_.names.contains(bot));
    EXPECT_FALSE(grace_.names.contains(bot));

    ada_.send(packets::VWCompanionRequestPacket{true});
    wait_for_news();
    EXPECT_EQ(grace_.names.size(), 2U);
    ada_.send(packets::VWLeavePacket{});
    wait_for_news();
    EXPECT_TRUE(grace_.names.empty());
    EXPECT_EQ(world_.player_count(), 1U);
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
