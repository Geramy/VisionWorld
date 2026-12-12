#include <VWServer/World/WorldServer.hpp>

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>
#include <VWShared/Terrain/TerrainMap.hpp>

#include <gtest/gtest.h>

#include <map>
#include <optional>
#include <string>

namespace vw::server {
namespace {

using namespace std::chrono_literals;

constexpr PeerId kServer{1000};

/// Stands in for a headset and remembers what the server told it.
class TestHeadset {
public:
    TestHeadset(net::LoopbackNetwork& network, PeerId id) : transport_(network.attach(id)) {}

    template <packets::PacketType Packet>
    void send(const Packet& packet) { transport_.send(kServer, packet); }

    void receive() {
        transport_.poll([&](PeerId, packets::Channel channel, ByteView frame) {
            EXPECT_EQ(packets::ClientDispatcher::dispatch(channel, frame, *this),
                      packets::DispatchResult::Handled);
        });
    }

    void operator()(const packets::VWWelcomePacket& packet) { player = packet.player(); }
    void operator()(const packets::VWVersionRefusedPacket& packet) {
        needed_version = packet.server_version();
    }
    void operator()(const packets::VWPlayerJoinedPacket& packet) { names[packet.player()] = packet.display_name(); }
    void operator()(const packets::VWPlayerLeftPacket& packet) { names.erase(packet.player()); }
    void operator()(const packets::VWAvatarsPacket& packet) {
        avatars.clear();
        for (const auto& avatar : packet.avatars()) {
            avatars.emplace(PlayerId{avatar.player_id()}, avatar);
        }
    }

    void operator()(const packets::VWTerrainChunkPacket& packet) { land.put(packet.chunk()); }
    void operator()(const packets::VWTerrainGonePacket& packet) { land.remove(packet.chunk()); }

    void operator()(const packets::VWCloudWeatherPacket&) { ++skies; }
    void operator()(const packets::VWLandOverviewPacket&) {}
    void operator()(const packets::VWLandAnswerPacket&) {}
    void operator()(const packets::VWOwnLandPacket&) {}
    void operator()(const packets::VWCityPacket&) {}
    void operator()(const packets::VWLandRightsPacket&) {}
    void operator()(const packets::VWEntryRefusedPacket&) {}
    void operator()(const packets::VWLandFactsPacket&) {}
    void operator()(const packets::VWOwnGroupsPacket&) {}
    void operator()(const packets::VWTravelAnswerPacket& packet) { travel = packet.result(); }

    PlayerId player{};
    std::map<PlayerId, std::string> names;
    std::map<PlayerId, wire::AvatarState> avatars;
    TerrainMap land;
    int skies = 0;
    std::optional<packets::TravelResult> travel;
    std::optional<std::uint32_t> needed_version;

private:
    net::LoopbackTransport transport_;
};

class WorldServerTest : public testing::Test {
protected:
    void step(Duration after = 33ms) {
        now_ += after;
        world_.step(now_);
        ada_.receive();
        grace_.receive();
    }

    /// Waits, as the steps here take no time.
    void work_out_land(const wire::WorldPosition& place) {
        world_.land().generator().wait_for(place);
    }

    void join_both() {
        ada_.send(packets::VWHelloPacket{kProtocolVersion, "Ada"});
        grace_.send(packets::VWHelloPacket{kProtocolVersion, "Grace"});
        wait_for_news();
    }

    void wait_for_news() {
        for (auto i = 0U; i < PresenceNews::kStepsBetweenTurns; ++i) {
            step();
        }
    }

    packets::VWMovePacket move(std::uint32_t sequence, float metres) {
        return packets::VWMovePacket{{sequence, 0, moved_by(rules_.spawn, {metres, 0, 0}), {}, 0}};
    }

    net::LoopbackNetwork network_;
    net::LoopbackTransport transport_ = network_.attach(kServer);
    WorldRules rules_;
    WorldServer<net::LoopbackTransport> world_{transport_, rules_};
    TestHeadset ada_{network_, PeerId{1}};
    TestHeadset grace_{network_, PeerId{2}};
    TimePoint now_{};
};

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

TEST_F(WorldServerTest, OthersSeeATravellerGoAndTheyGetTheNewLand) {
    join_both();
    const auto far = moved_by(rules_.spawn, {-200, 0, 1500});
    ada_.send(packets::VWTravelRequestPacket::to_place(1, 0, far));
    step();
    EXPECT_FALSE(ada_.travel) << "nobody knows the land there yet";
    work_out_land(far);
    wait_for_news();
    ASSERT_EQ(ada_.travel, packets::TravelResult::Granted);
    EXPECT_FALSE(grace_.avatars.contains(ada_.player));
    EXPECT_TRUE(grace_.names.empty());
    for (int i = 0; i < 100; ++i) {
        step();
    }
    const auto& place = ada_.avatars.at(ada_.player).position();
    EXPECT_LT(length(offset_between(place, far)), 200.0F);
    EXPECT_EQ(ada_.land.height_at(place), place.local().y());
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
