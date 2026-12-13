#include <VWClientCore/World/WorldClient.hpp>

#include "Cities.hpp"

#include <VWShared/Net/LoopbackNetwork.hpp>
#include <VWShared/Terrain/LandSpot.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

namespace vw::client {
namespace {

constexpr PeerId kServer{1000};
constexpr PeerId kVisitor{1};
const wire::WorldPosition kSpawn = kCities.place(0, 0, {512, 0, 512});

class WorldClientTest : public testing::Test {
protected:
    void SetUp() override {
        server_.send(kVisitor, packets::VWWelcomePacket{PlayerId{1}, 30, kSpawn});
    }

    void tell(std::uint32_t tick, std::uint64_t player) {
        server_.send(kVisitor, packets::VWAvatarsPacket{tick, {{player, 0, kSpawn, {}, 0, 1}}});
        client_.receive();
    }

    net::LoopbackNetwork network_;
    net::LoopbackTransport server_ = network_.attach(kServer);
    net::LoopbackTransport transport_ = network_.attach(kVisitor);
    WorldClient<net::LoopbackTransport> client_{transport_, kServer};
};

TEST_F(WorldClientTest, PutsTheWorldTogetherFromSeveralPackets) {
    tell(100, 1);
    tell(100, 2);
    tell(101, 3);
    tell(99, 4);
    EXPECT_EQ(client_.update_count(), 2U);
    EXPECT_EQ(client_.newest_tick(), 101U);
    EXPECT_EQ(client_.others().in_view().size(), 3U);
}

TEST_F(WorldClientTest, StandsStillUntilTheServerAnswersAndThenAtTheNewPlace) {
    using packets::TravelResult;
    const auto heard = [&] {
        std::vector<std::uint8_t> ids;
        server_.poll([&](PeerId, packets::Channel, ByteView frame) {
            ids.push_back(static_cast<std::uint8_t>(frame[0]));
        });
        return ids;
    };
    const wire::WorldPosition place = kCities.place(3, 0, {1, 2, 3});
    const auto answer = [&](std::uint32_t request, TravelResult result) {
        server_.send(kVisitor, packets::VWTravelAnswerPacket{request, result, place});
        client_.receive();
    };
    client_.receive();
    client_.travel_to(place);
    client_.travel_to(PlayerId{2});
    client_.move_by({1, 0, 0}, 0.1F, 0);
    EXPECT_EQ(heard(), std::vector{static_cast<std::uint8_t>(packets::PacketId::TravelRequest)});
    EXPECT_TRUE(client_.is_travelling());

    answer(77, TravelResult::Granted);
    EXPECT_TRUE(client_.is_travelling()) << "not the answer to this request";
    answer(1, TravelResult::TooSoon);
    EXPECT_EQ(client_.take_travel_answer()->result(), TravelResult::TooSoon);
    EXPECT_FALSE(client_.take_travel_answer());
    EXPECT_EQ(client_.own()->position(), kSpawn);

    client_.travel_to(PlayerId{2});
    answer(2, TravelResult::Granted);
    EXPECT_EQ(client_.own()->position(), place);
    EXPECT_FALSE(client_.is_travelling());
    client_.move_by({1, 0, 0}, 0.1F, 0);
    EXPECT_EQ(heard().size(), 2U);
    EXPECT_EQ(client_.correction_count(), 0U);
}

TEST_F(WorldClientTest, AsksAboutFarLandOneTileAtATime) {
    const globe::PieceId tile{.patch = 1, .level = OverviewTile::kFar, .column = 2, .row = 5};
    const auto questions = [&] {
        auto count = 0;
        server_.poll([&](PeerId, packets::Channel, ByteView) { ++count; });
        return count;
    };
    client_.ask_overview(tile, 0);
    EXPECT_FALSE(client_.awaits_overview()) << "not in the world yet";
    client_.receive();
    client_.ask_overview(tile, 0);
    client_.ask_overview({}, 0);
    EXPECT_EQ(questions(), 1);
    EXPECT_FALSE(client_.take_overview());

    server_.send(kVisitor, packets::VWLandOverviewPacket{tile});
    client_.receive();
    EXPECT_EQ(client_.take_overview()->tile(), tile);
    EXPECT_FALSE(client_.take_overview());
    client_.ask_overview({}, 0);
    EXPECT_EQ(questions(), 1);
}

TEST_F(WorldClientTest, IgnoresWhatIsFarTooLate) {
    tell(100, 2);
    tell(100 - packets::VWAvatarsPacket::kForgetAfterTicks, 3);
    EXPECT_EQ(client_.others().in_view().size(), 1U);
}

TEST_F(WorldClientTest, KeepsLandUntilTheServerTakesItBack) {
    const auto tell_height = [&](std::uint32_t version, std::int32_t centimetres) {
        server_.send(kVisitor, packets::VWTerrainChunkPacket{std::make_shared<const TerrainChunk>(
                                   LandSpot::at(kSpawn, globe::PieceId::kFinest).piece, version,
                                   std::vector<std::int32_t>(TerrainChunk::kSampleCount, centimetres))});
        client_.receive();
    };
    EXPECT_FALSE(client_.land().height_at(kSpawn));
    tell_height(1, 150);
    EXPECT_EQ(client_.land().height_at(kSpawn), 1.5F);
    tell_height(2, 200);
    EXPECT_EQ(client_.land().height_at(kSpawn), 2.0F);
    EXPECT_EQ(client_.repeated_land_count(), 0U);
    tell_height(2, 200);
    EXPECT_EQ(client_.repeated_land_count(), 1U);

    server_.send(kVisitor, packets::VWTerrainGonePacket{LandSpot::at(kSpawn, globe::PieceId::kFinest).piece});
    client_.receive();
    EXPECT_FALSE(client_.land().height_at(kSpawn));
    EXPECT_EQ(client_.land_change_count(), 4U);
}

}  // namespace
}  // namespace vw::client
