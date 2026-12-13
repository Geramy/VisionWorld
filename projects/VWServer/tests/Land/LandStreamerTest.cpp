#include "../../../VWNature/tests/Planet/SmallPlanet.hpp"

#include <VWServer/Land/LandStreamer.hpp>

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Terrain/LandSight.hpp>
#include <VWShared/Terrain/LandSpot.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <map>

namespace vw::server {
namespace {

using globe::PieceId;
using packets::VWTerrainChunkPacket;

/// Notes what is sent, and can pretend that a player's connection is slow.
class LandNotebook : public net::ITransport<LandNotebook> {
public:
    std::vector<PieceId> received;
    std::map<PieceId, std::uint32_t> kept;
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
    }

    void go_to(const wire::WorldPosition& place) {
        sessions_.find(kPeer)->accept({++moves_, 0, place, {}, 0}, {});
    }

    void ask(const PieceId& tile, std::uint32_t known_version = 0) {
        streamer_.ask(*sessions_.find(kPeer), {tile, known_version});
    }

    void run(int ticks) {
        for (int i = 0; i < ticks; ++i) {
            streamer_.stream(notebook_, sessions_);
            store_.maker().finish();
        }
    }

    static constexpr PeerId kPeer{1};

    WorldRules rules_;
    SessionTable sessions_;
    LandStore store_{nature::LandMaker{}};
    LandStreamer streamer_{rules_, store_};
    LandNotebook notebook_;
    std::uint32_t moves_ = 0;
    const PieceId centre_ = LandSpot::at(rules_.spawn).piece;
    const std::size_t in_sight_ = LandSight::around(centre_).size();
    /// A tile of the map around the spawn.
    const PieceId tile_ = centre_.within(OverviewTile::kFar);
};

TEST_F(LandStreamerTest, SendsTheNearestFirstAndEverythingOnce) {
    run(300);
    ASSERT_EQ(notebook_.received.size(), in_sight_);
    EXPECT_EQ(notebook_.kept.size(), in_sight_);
    EXPECT_EQ(notebook_.received, LandSight::around(centre_));
    EXPECT_EQ(notebook_.received.front(), centre_);
}

TEST_F(LandStreamerTest, FollowsAPlayer) {
    auto place = rules_.spawn;
    for (int i = 0; i < 300; ++i) {
        place = moved_by(place, {10, 0, 3});
        go_to(place);
        run(10);
        ASSERT_TRUE(notebook_.kept.contains(LandSpot::at(place).piece));
    }
    run(100);
    EXPECT_GE(notebook_.kept.size(), in_sight_);
    EXPECT_LE(notebook_.kept.size(), 2 * in_sight_) << "land left behind is forgotten";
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
    const auto changed = centre_.neighbours()[1];
    store_.reshape(changed, std::vector<std::int32_t>(TerrainChunk::kSampleCount, 100));
    run(5);
    ASSERT_EQ(notebook_.received.size(), in_sight_ + 1);
    EXPECT_EQ(notebook_.received.back(), changed);
    EXPECT_EQ(notebook_.kept.at(changed), nature::LandMaker::kFirstVersion + 1);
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
    EXPECT_EQ(notebook_.received.size(), 2 * in_sight_);
}

TEST_F(LandStreamerTest, AnswersOneQuestionAboutFarLandOnceTheNearLandIsThere) {
    const auto& tile = tile_;
    ask(tile);
    ask(tile.beyond(globe::PatchNet::Side::FirstRow));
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
    const auto maker = nature::SmallPlanet::land();
    const auto far_away = LandSpot::at(
        nature::SmallPlanet::place_where(maker, [](float metres) { return metres > 200.0F; }), OverviewTile::kNear);
    LandStore store{maker};
    LandStreamer streamer{rules_, store};
    const auto run_until_worked_out = [&](int ticks) {
        for (int i = 0; i < ticks; ++i) {
            streamer.stream(notebook_, sessions_);
            maker.finish();
        }
    };
    run_until_worked_out(300);
    streamer.ask(*sessions_.find(kPeer), {far_away.piece, 0});
    run_until_worked_out(1);
    EXPECT_TRUE(notebook_.overviews.empty());
    // First the area, then the piece of it.
    run_until_worked_out(2);
    EXPECT_EQ(notebook_.overviews.size(), 1U);
}

TEST_F(LandStreamerTest, AQuestionDoesNotOutliveItsPlayer) {
    ask(tile_);
    sessions_.leave(kPeer);
    sessions_.join(PeerId{2}, "Grace", rules_.spawn, {});
    run(300);
    EXPECT_TRUE(notebook_.overviews.empty());
}

TEST_F(LandStreamerTest, ManyQuestionsKeepToTheRate) {
    run(300);
    const auto first = centre_.within(OverviewTile::kNear);
    for (std::uint32_t i = 0; i < 300; ++i) {
        ask({.patch = first.patch, .level = first.level, .column = first.column + i / 30, .row = first.row + i % 30});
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
