#include <VWClientCore/World/WorldClient.hpp>

#include <VWShared/Net/LoopbackNetwork.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

constexpr PeerId kServer{1000};
constexpr PeerId kVisitor{1};
const wire::WorldPosition kSpawn{0, 0, wire::Vec3{512, 0, 512}};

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

TEST_F(WorldClientTest, IgnoresWhatIsFarTooLate) {
    tell(100, 2);
    tell(100 - packets::VWAvatarsPacket::kForgetAfterTicks, 3);
    EXPECT_EQ(client_.others().in_view().size(), 1U);
}

TEST_F(WorldClientTest, KeepsLandUntilTheServerTakesItBack) {
    const auto tell_height = [&](std::uint32_t version, std::int32_t centimetres) {
        server_.send(kVisitor, packets::VWTerrainChunkPacket{std::make_shared<const TerrainChunk>(
                                   TerrainChunkId::containing(kSpawn), version,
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

    server_.send(kVisitor, packets::VWTerrainGonePacket{TerrainChunkId::containing(kSpawn)});
    client_.receive();
    EXPECT_FALSE(client_.land().height_at(kSpawn));
    EXPECT_EQ(client_.land_change_count(), 4U);
}

}  // namespace
}  // namespace vw::client
