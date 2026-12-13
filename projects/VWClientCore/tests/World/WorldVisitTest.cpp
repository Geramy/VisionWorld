#include <VWClientCore/World/WorldVisit.hpp>

#include <VWClientCore/Land/FarSight.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <vector>

namespace vw::client {
namespace {

constexpr PeerId kServer{1000};
constexpr PeerId kVisitor{1};
const wire::WorldPosition kSpawn{0, 0, wire::Vec3{512, 0, 512}};

class WorldVisitTest : public testing::Test {
protected:
    std::optional<wire::Move> last_move() {
        std::optional<wire::Move> move;
        server_.poll([&](PeerId, packets::Channel channel, ByteView frame) {
            packets::ServerDispatcher::dispatch(channel, frame, [&](const auto& packet) {
                if constexpr (requires { packet.move(); }) {
                    move = packet.move();
                }
            });
        });
        return move;
    }

    /// Metres from where the server lets them in.
    static WorldStance at(float x, float z, float yaw = 0.0F, float metres_up = 0.0F) {
        return {.place = moved_by(kSpawn, {x, 0, z}), .yaw = yaw, .metres_up = metres_up};
    }

    net::LoopbackNetwork network_;
    net::LoopbackTransport server_ = network_.attach(kServer);
    net::LoopbackTransport client_ = network_.attach(kVisitor);
    std::uint32_t visits_ = 6;
    WorldVisit<net::LoopbackTransport> visit_{client_, kServer, visits_, "Ada"};
};

TEST_F(WorldVisitTest, PutsTheRoomWhereTheServerLetThePlayerIn) {
    visit_.stand(at(1, 2), 0.1F, 0);
    EXPECT_FALSE(last_move());

    server_.send(kVisitor, packets::VWWelcomePacket{PlayerId{1}, 30, kSpawn});
    EXPECT_FALSE(visit_.receive());
    EXPECT_TRUE(visit_.is_joined());

    visit_.stand(at(1, 2, 0.5F), 0.1F, 10);
    visit_.stand(at(-3, 2, 0.5F), 0.1F, 20);
    const auto move = last_move();
    ASSERT_TRUE(move);
    const auto walked = offset_between(kSpawn, move->position());
    EXPECT_FLOAT_EQ(walked.x(), -3.0F);
    EXPECT_FLOAT_EQ(walked.z(), 2.0F);
    EXPECT_FLOAT_EQ(move->velocity().x(), -40.0F);
    EXPECT_FLOAT_EQ(move->yaw(), 0.5F);
}

TEST_F(WorldVisitTest, KnowsWhetherTheAppOrTheServerHasToBeUpdated) {
    const auto refuse = [&](std::uint32_t server_version) {
        server_.send(kVisitor, packets::VWVersionRefusedPacket{server_version});
        static_cast<void>(visit_.receive());
    };
    EXPECT_FALSE(visit_.door().is_app_too_old());
    EXPECT_FALSE(visit_.door().is_server_too_old());

    refuse(kProtocolVersion + 1);
    EXPECT_TRUE(visit_.door().is_app_too_old());
    EXPECT_FALSE(visit_.door().is_server_too_old());

    refuse(kProtocolVersion - 1);
    EXPECT_FALSE(visit_.door().is_app_too_old());
    EXPECT_TRUE(visit_.door().is_server_too_old());
    EXPECT_FALSE(visit_.is_joined());
}

TEST_F(WorldVisitTest, KnowsForHowLongThePlayerIsSuspended) {
    EXPECT_FALSE(visit_.door().suspension());
    const land::Term term{.until = land::Time{std::chrono::hours{1}}};
    server_.send(kVisitor, packets::VWSuspendedPacket{term});
    static_cast<void>(visit_.receive());
    EXPECT_EQ(visit_.door().suspension(), term);
    EXPECT_FALSE(visit_.is_joined());
}

TEST_F(WorldVisitTest, HearsThatThePersonWentOnWithAnotherDevice) {
    server_.send(kVisitor, packets::VWWelcomePacket{PlayerId{1}, 30, kSpawn});
    static_cast<void>(visit_.receive());
    EXPECT_FALSE(visit_.door().is_on_other_device());
    server_.send(kVisitor, packets::VWOtherDevicePacket{});
    static_cast<void>(visit_.receive());
    EXPECT_TRUE(visit_.door().is_on_other_device());
}

TEST_F(WorldVisitTest, ReportsTheOthersWithoutThePlayer) {
    server_.send(kVisitor, packets::VWWelcomePacket{PlayerId{1}, 30, kSpawn});
    server_.send(kVisitor, packets::VWPlayerJoinedPacket{PlayerId{2}, "Grace"});
    server_.send(kVisitor, packets::VWAvatarsPacket{
                               5, {{1, 0, kSpawn, {}, 0, 1}, {2, 0, kSpawn, {}, 0, 1}}});
    const auto snapshot = visit_.receive();
    ASSERT_TRUE(snapshot);
    EXPECT_EQ(snapshot->visit, 7U);
    EXPECT_EQ(snapshot->server_tick, 5U);
    EXPECT_EQ(snapshot->tick_rate_hz, 30U);
    ASSERT_EQ(snapshot->avatars.size(), 1U);
    EXPECT_EQ(snapshot->avatars.front().player_id(), 2U);
    EXPECT_EQ(snapshot->names, std::vector<std::string>{"Grace"});
    ASSERT_EQ(snapshot->sightings.size(), 1U);
    EXPECT_EQ(snapshot->sightings.front().tick, 5U);
    EXPECT_EQ(visit_.others_in_view(), 1U);
    EXPECT_FALSE(visit_.receive());
}

TEST_F(WorldVisitTest, SomeoneBlockedHasNoName) {
    server_.send(kVisitor, packets::VWWelcomePacket{PlayerId{1}, 30, kSpawn, PersonId{11}});
    server_.send(kVisitor, packets::VWPlayerJoinedPacket{PlayerId{2}, "Grace", PersonId{12}});
    server_.send(kVisitor, packets::VWFriendsPacket{{.friends = {},
                                                     .blocked = {{PersonId{12}, "Grace"}},
                                                     .openness = land::Openness::Nothing}});
    server_.send(kVisitor, packets::VWAvatarsPacket{5, {{2, 0, kSpawn, {}, 0, 1}}});
    const auto snapshot = visit_.receive();
    ASSERT_TRUE(snapshot);
    EXPECT_EQ(snapshot->names, std::vector<std::string>{""});
    EXPECT_EQ(snapshot->blocked, std::set{PlayerId{2}});
}

TEST_F(WorldVisitTest, StandsOnTheServersLand) {
    server_.send(kVisitor, packets::VWWelcomePacket{PlayerId{1}, 30, kSpawn});
    static_cast<void>(visit_.receive());
    EXPECT_FALSE(visit_.take_land());

    const auto send_flat = [this](std::int32_t centimetres) {
        server_.send(kVisitor, packets::VWTerrainChunkPacket{std::make_shared<const TerrainChunk>(
                                   TerrainChunkId::containing(kSpawn), 1,
                                   std::vector(TerrainChunk::kSampleCount, centimetres))});
        static_cast<void>(visit_.receive());
    };
    send_flat(450);
    const auto land = visit_.take_land();
    ASSERT_TRUE(land);
    EXPECT_EQ(land->visit, 7U);
    EXPECT_EQ(land->chunks.size(), 1U);
    EXPECT_FALSE(visit_.take_land());

    visit_.stand(at(1, 2), 0.1F, 10);
    EXPECT_FLOAT_EQ(last_move()->position().local().y(), 4.5F);
    visit_.stand(at(1, 2, 0, 0.5F), 0.1F, 15);
    EXPECT_FLOAT_EQ(last_move()->position().local().y(), 5.0F) << "in a jump";
    // No land has arrived to the west.
    visit_.stand(at(-1, 2), 0.1F, 20);
    EXPECT_FLOAT_EQ(last_move()->position().local().y(), 4.5F);

    // Out of their depth they float.
    send_flat(-5000);
    visit_.stand(at(1, 2), 0.1F, 30);
    EXPECT_FLOAT_EQ(last_move()->position().local().y(), kSeaLevelMetres - 1.0F);
}

TEST_F(WorldVisitTest, GetsTheFarLandAroundThePlayerOneTileAfterTheOther) {
    server_.send(kVisitor, packets::VWWelcomePacket{PlayerId{1}, 30, kSpawn});
    static_cast<void>(visit_.receive());
    EXPECT_FALSE(visit_.take_overview());
    auto rounds = 0U;
    LandSurvey::Tiles tiles;
    for (auto has_asked = true; has_asked; ++rounds) {
        static_cast<void>(visit_.receive());
        has_asked = false;
        server_.poll([&](PeerId, packets::Channel channel, ByteView frame) {
            packets::ServerDispatcher::dispatch(channel, frame, [&](const auto& packet) {
                if constexpr (requires { packet.known_version(); }) {
                    EXPECT_FALSE(has_asked) << "one at a time";
                    has_asked = true;
                    server_.send(kVisitor, packets::VWLandOverviewPacket{
                                               std::make_shared<const OverviewTile>(
                                                   packet.tile(), 1,
                                                   std::vector<std::int32_t>(
                                                       TerrainChunk::kSampleCount))});
                }
            });
        });
        tiles = visit_.take_overview().value_or(tiles);
    }
    EXPECT_EQ(tiles.size(), FarSight::tiles_around(kSpawn).size());
    EXPECT_EQ(rounds, tiles.size() + 1);
}

TEST_F(WorldVisitTest, TellsOnceWhereTheServerPutThePlayer) {
    server_.send(kVisitor, packets::VWWelcomePacket{PlayerId{1}, 30, kSpawn});
    static_cast<void>(visit_.receive());
    for (std::uint32_t i = 0; i <= OwnMovement::kMaxUnconfirmedMoves; ++i) {
        visit_.stand(at(500, 0), 0.03F, i);
    }
    EXPECT_FALSE(visit_.take_correction());

    const auto allowed = moved_by(kSpawn, {4, 0, -2});
    for (std::uint32_t tick = 5; tick <= 5 + OwnMovement::kMaxPicturesWithoutNews; ++tick) {
        server_.send(kVisitor, packets::VWAvatarsPacket{tick, {{1, 0, allowed, {}, 0, 1}}});
    }
    static_cast<void>(visit_.receive());
    const auto correction = visit_.take_correction();
    ASSERT_TRUE(correction);
    EXPECT_FLOAT_EQ(length(offset_between(allowed, *correction)), 0.0F);
    EXPECT_FALSE(visit_.take_correction());
}

TEST_F(WorldVisitTest, BeginsAnewWhereTheyTravelTo) {
    const wire::WorldPosition far{40, -3, wire::Vec3{100, 5, 200}};
    server_.send(kVisitor, packets::VWWelcomePacket{PlayerId{1}, 30, kSpawn});
    static_cast<void>(visit_.receive());

    visit_.travel_to(far);
    EXPECT_TRUE(visit_.is_travelling());
    server_.send(kVisitor, packets::VWTravelAnswerPacket{1, packets::TravelResult::Granted, far});
    server_.send(kVisitor, packets::VWAvatarsPacket{5, {{1, 0, far, {}, 0, 1}}});
    const auto snapshot = visit_.receive();
    EXPECT_FALSE(visit_.is_travelling());
    EXPECT_EQ(visit_.take_travel_answer(), packets::TravelResult::Granted);
    EXPECT_FALSE(visit_.take_travel_answer());
    EXPECT_EQ(visit_.number(), 8U);
    ASSERT_TRUE(snapshot);
    EXPECT_EQ(snapshot->visit, 8U);
    EXPECT_EQ(snapshot->start.sector_x(), 40);
    EXPECT_EQ(visit_.take_land()->visit, 8U);

    visit_.stand({.place = moved_by(far, {2, 0, 0})}, 0.1F, 10);
    EXPECT_FLOAT_EQ(last_move()->position().local().x(), 102.0F);
}

TEST_F(WorldVisitTest, HasTheServersSky) {
    server_.send(kVisitor, packets::VWWelcomePacket{PlayerId{1}, 30, kSpawn});
    static_cast<void>(visit_.receive());
    EXPECT_FALSE(visit_.weather_at(std::chrono::steady_clock::now()));

    CloudWeather weather;
    weather.cover = 0.8F;
    server_.send(kVisitor, packets::VWCloudWeatherPacket{5, weather});
    server_.send(kVisitor, packets::VWAvatarsPacket{5, {{1, 0, kSpawn, {}, 0, 1}}});
    static_cast<void>(visit_.receive());
    const auto told = visit_.weather_at(std::chrono::steady_clock::now());
    ASSERT_TRUE(told);
    EXPECT_FLOAT_EQ(told->cover, 0.8F);
}

}  // namespace
}  // namespace vw::client
