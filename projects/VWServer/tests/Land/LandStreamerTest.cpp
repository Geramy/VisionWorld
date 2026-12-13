#include <VWServer/Land/LandStreamer.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <map>

namespace vw::server {
namespace {

using packets::VWTerrainChunkPacket;

/// Notes what is sent, and can pretend that a player's connection is slow.
class LandNotebook : public net::ITransport<LandNotebook> {
public:
    std::vector<TerrainChunkId> received;
    std::map<TerrainChunkId, std::uint32_t> kept;
    std::vector<packets::VWLandOverviewPacket> overviews;
    std::size_t bytes = 0;
    std::size_t waiting = 0;

private:
    friend class net::ITransport<LandNotebook>;

    bool do_send(PeerId, packets::Channel, ByteBuffer frame) {
        const auto payload = ByteView{frame}.subspan(1);
        if (frame[0] == static_cast<std::byte>(packets::PacketId::LandOverview)) {
            overviews.push_back(*packets::VWLandOverviewPacket::parse(payload));
        } else if (const auto chunk = VWTerrainChunkPacket::parse(payload)) {
            received.push_back(chunk->chunk()->id());
            kept.insert_or_assign(chunk->chunk()->id(), chunk->chunk()->version());
            bytes += frame.size();
        } else if (const auto gone = packets::VWTerrainGonePacket::parse(payload)) {
            EXPECT_EQ(kept.erase(gone->chunk()), 1U);
        }
        return true;
    }
    std::size_t do_unsent_bytes(PeerId) const { return waiting; }
};

class LandStreamerTest : public testing::Test {
protected:
    void SetUp() override {
        sessions_.join(kPeer, "Ada", rules_.spawn, {});
        store_.generator().wait_for(rules_.spawn);
    }

    void go_to(const wire::WorldPosition& place) {
        sessions_.find(kPeer)->accept({++moves_, 0, place, {}, 0}, {});
    }

    void ask(const OverviewTileId& tile, std::uint32_t known_version = 0) {
        streamer_.ask(*sessions_.find(kPeer), {tile, known_version});
    }

    void run(int ticks) {
        for (int i = 0; i < ticks; ++i) {
            streamer_.stream(notebook_, sessions_);
            store_.generator().finish();
        }
    }

    static constexpr PeerId kPeer{1};
    static constexpr std::size_t kChunksInSight = 69;

    WorldRules rules_;
    SessionTable sessions_;
    LandStore store_{nature::LandGenerator{1, rules_.spawn}};
    LandStreamer streamer_{rules_, store_};
    LandNotebook notebook_;
    std::uint32_t moves_ = 0;
};

TEST_F(LandStreamerTest, SendsTheNearestFirstAndEverythingOnce) {
    run(300);
    ASSERT_EQ(notebook_.received.size(), kChunksInSight);
    EXPECT_EQ(notebook_.kept.size(), kChunksInSight);
    const auto centre = TerrainChunkId::containing(rules_.spawn);
    EXPECT_TRUE(std::ranges::is_sorted(notebook_.received, {}, [&](const TerrainChunkId& id) {
        return (id.x - centre.x) * (id.x - centre.x) + (id.z - centre.z) * (id.z - centre.z);
    }));
}

TEST_F(LandStreamerTest, FollowsAPlayerAcrossSectors) {
    auto place = rules_.spawn;
    for (int i = 0; i < 300; ++i) {
        place = moved_by(place, {10, 0, 3});
        go_to(place);
        run(10);
        ASSERT_TRUE(notebook_.kept.contains(TerrainChunkId::containing(place)));
    }
    run(100);
    EXPECT_GE(notebook_.kept.size(), kChunksInSight);
    EXPECT_LE(notebook_.kept.size(), 110U) << "land left behind is forgotten";
    auto received = notebook_.received;
    std::ranges::sort(received);
    EXPECT_TRUE(std::ranges::adjacent_find(received) == received.end()) << "sent twice";
}

TEST_F(LandStreamerTest, WalkingToAndFroSendsNothingAgain) {
    const auto over_the_edge = moved_by(rules_.spawn, {-1, 0, 0});
    run(300);
    go_to(over_the_edge);
    run(300);
    const auto received = notebook_.received.size();
    for (int i = 0; i < 20; ++i) {
        go_to(i % 2 == 0 ? rules_.spawn : over_the_edge);
        run(5);
    }
    EXPECT_EQ(notebook_.received.size(), received);
}

TEST_F(LandStreamerTest, SendsChangedLandAgain) {
    run(300);
    store_.reshape({3, 3}, std::vector<std::int32_t>(TerrainChunk::kSampleCount, 100));
    run(5);
    ASSERT_EQ(notebook_.received.size(), kChunksInSight + 1);
    EXPECT_EQ(notebook_.received.back(), (TerrainChunkId{3, 3}));
    EXPECT_EQ(notebook_.kept.at({3, 3}), nature::LandGenerator::kFirstVersion + 1);
}

TEST_F(LandStreamerTest, KeepsToTheRateAndWaitsForSlowConnections) {
    rules_.land_bytes_per_second = 30'000;
    LandStreamer slow{rules_, store_};
    for (int i = 0; i < 60; ++i) {
        slow.stream(notebook_, sessions_);
    }
    EXPECT_GT(notebook_.bytes, 40'000U);
    EXPECT_LT(notebook_.bytes, 75'000U) << "two seconds and at most one chunk more";

    const auto received = notebook_.received.size();
    notebook_.waiting = 100'000;
    run(50);
    EXPECT_EQ(notebook_.received.size(), received);
}

TEST_F(LandStreamerTest, MakesLittleNewLandAtOnce) {
    rules_.land_bytes_per_second = 100'000'000;
    LandStreamer fast{rules_, store_};
    fast.stream(notebook_, sessions_);
    EXPECT_EQ(notebook_.received.size(), rules_.new_land_per_tick);
}

TEST_F(LandStreamerTest, ANewcomerInAnOldSlotGetsAllLand) {
    run(300);
    sessions_.leave(kPeer);
    sessions_.join(PeerId{2}, "Grace", rules_.spawn, {});
    run(300);
    EXPECT_EQ(notebook_.received.size(), 2 * kChunksInSight);
}

TEST_F(LandStreamerTest, AnswersOneQuestionAboutFarLandOnceTheNearLandIsThere) {
    const OverviewTileId tile{.level = OverviewTileId::kFar, .x = 1, .z = -1};
    ask(tile);
    ask({.level = OverviewTileId::kNear});
    run(5);
    EXPECT_TRUE(notebook_.overviews.empty());
    run(300);
    ASSERT_EQ(notebook_.overviews.size(), 1U);
    EXPECT_EQ(notebook_.overviews[0].tile(), tile);
    ASSERT_TRUE(notebook_.overviews[0].land());

    ask(tile, notebook_.overviews[0].land()->version());
    run(1);
    ASSERT_EQ(notebook_.overviews.size(), 2U);
    EXPECT_FALSE(notebook_.overviews[1].land()) << "they have the newest";

    ask({.level = 200});
    run(1);
    ASSERT_EQ(notebook_.overviews.size(), 3U);
    EXPECT_FALSE(notebook_.overviews[2].land()) << "there is none";
}

TEST_F(LandStreamerTest, AnswersWhenTheLandIsWorkedOutAndNotBefore) {
    const OverviewTileId far_away{.level = OverviewTileId::kNear, .x = 40, .z = 0};
    run(300);
    ask(far_away);
    run(1);
    EXPECT_TRUE(notebook_.overviews.empty());
    run(1);
    EXPECT_EQ(notebook_.overviews.size(), 1U);
}

TEST_F(LandStreamerTest, AQuestionDoesNotOutliveItsPlayer) {
    ask({});
    sessions_.leave(kPeer);
    sessions_.join(PeerId{2}, "Grace", rules_.spawn, {});
    run(300);
    EXPECT_TRUE(notebook_.overviews.empty());
}

TEST_F(LandStreamerTest, ManyQuestionsKeepToTheRate) {
    run(300);
    for (std::int64_t i = 0; i < 300; ++i) {
        ask({.level = OverviewTileId::kNear, .x = i / 30 - 5, .z = i % 30 - 15});
        run(1);
    }
    std::size_t bytes = 0;
    for (const auto& overview : notebook_.overviews) {
        bytes += overview.packed_size();
    }
    EXPECT_GT(notebook_.overviews.size(), 20U);
    EXPECT_LT(bytes, 10 * rules_.land_bytes_per_second + 32 * 1024);
}

}  // namespace
}  // namespace vw::server
