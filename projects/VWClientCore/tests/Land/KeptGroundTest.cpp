#include <VWClientCore/Land/KeptGround.hpp>

#include <gtest/gtest.h>

#include <set>

namespace vw::client {
namespace {

constexpr std::size_t kAll = KeptTile::kRings * KeptTile::kPerSide * KeptTile::kPerSide;

/// Land everywhere, or only where `is_known` says so.
struct Land {
    KeptGround::Source source = std::make_shared<int>(0);
    bool (*is_known)(const TerrainChunkId&) = [](const TerrainChunkId&) { return true; };

    KeptGround::Source operator()(const TerrainChunkId& chunk) const { return is_known(chunk) ? source : nullptr; }
};

TEST(KeptTileTest, LiesInsideOneChunkAlsoBelowZero) {
    EXPECT_EQ((KeptTile{0, -1, 0}.chunk()), (TerrainChunkId{-1, 0}));
    EXPECT_DOUBLE_EQ((KeptTile{0, -1, 0}.x_in_chunk()), 127.5);
    EXPECT_EQ((KeptTile{8, -1, 3}.chunk()), (TerrainChunkId{-1, 3}));
    EXPECT_DOUBLE_EQ((KeptTile{8, -1, 3}.x_in_chunk()), 0.0);
    EXPECT_EQ((KeptTile{3, 33, 0}.chunk()), (TerrainChunkId{1, 0}));
    EXPECT_DOUBLE_EQ((KeptTile{3, 33, 0}.x_in_chunk()), 4.0);
}

TEST(KeptGroundTest, MakesWideRingsFirstAndNoTileTwice) {
    KeptGround ground;
    ground.move_to(1000.3, -20.7);
    const Land land;
    std::set<KeptTile> made;
    std::size_t last_ring = KeptTile::kRings;
    for (auto next = ground.renew(100, land); !next.empty(); next = ground.renew(100, land)) {
        for (const auto& tile : next) {
            EXPECT_LE(tile.ring, last_ring);
            last_ring = tile.ring;
            EXPECT_TRUE(made.insert(tile).second);
        }
    }
    EXPECT_EQ(made.size(), kAll);
}

TEST(KeptGroundTest, WalkingOnMakesOnlyWhatComesIntoReach) {
    KeptGround ground;
    const Land land;
    ground.move_to(0.0, 0.0);
    EXPECT_EQ(ground.renew(kAll, land).size(), kAll);
    EXPECT_TRUE(ground.renew(kAll, land).empty());
    ground.move_to(0.5, 0.0);
    const auto next = ground.renew(kAll, land);
    EXPECT_EQ(next.size(), static_cast<std::size_t>(KeptTile::kPerSide) * 2);
}

TEST(KeptGroundTest, ReachesAsFarAsEverythingIsThere) {
    KeptGround ground;
    const Land land;
    ground.move_to(10.0, 10.0);
    (void)ground.renew(0, land);
    EXPECT_DOUBLE_EQ(ground.reach(8), 0.0);
    constexpr std::size_t kOneRing = KeptTile::kPerSide * KeptTile::kPerSide;
    (void)ground.renew(kOneRing, land);
    EXPECT_GE(ground.reach(8), 7.5 * KeptTile::metres_of(8));
    EXPECT_DOUBLE_EQ(ground.reach(7), 0.0);
    (void)ground.renew(kAll, land);
    for (std::size_t ring = 0; ring < KeptTile::kRings; ++ring) {
        EXPECT_GE(ground.reach(ring), 7.5 * KeptTile::metres_of(ring));
        EXPECT_LE(ground.reach(ring), 8.0 * KeptTile::metres_of(ring));
    }
}

TEST(KeptGroundTest, WaitsForLandThatIsNotKnownYet) {
    KeptGround ground;
    ground.move_to(64.0, 64.0);
    Land land{.is_known = [](const TerrainChunkId& chunk) { return chunk == TerrainChunkId{0, 0}; }};
    (void)ground.renew(kAll, land);
    EXPECT_GE(ground.reach(0), 3.75);
    EXPECT_DOUBLE_EQ(ground.reach(8), 64.0);
    land.is_known = [](const TerrainChunkId&) { return true; };
    ground.look_again();
    EXPECT_FALSE(ground.renew(kAll, land).empty());
    EXPECT_GE(ground.reach(8), 7.5 * KeptTile::metres_of(8));
}

TEST(KeptGroundTest, MakesChangedLandAgainButShowsTheOldUntilThen) {
    KeptGround ground;
    Land land;
    ground.move_to(0.0, 0.0);
    (void)ground.renew(kAll, land);
    const auto before = ground.reach(0);
    land.source = std::make_shared<int>(1);
    ground.look_again();
    EXPECT_EQ(ground.renew(10, land).size(), 10U);
    EXPECT_DOUBLE_EQ(ground.reach(0), before);
    EXPECT_EQ(ground.renew(kAll, land).size(), kAll - 10);
}

}  // namespace
}  // namespace vw::client
