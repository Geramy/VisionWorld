#include <VWClientCore/Land/KeptGround.hpp>

#include <gtest/gtest.h>

#include <set>

namespace vw::client {
namespace {

constexpr std::size_t kAll = KeptTile::kRings * KeptTile::kPerSide * KeptTile::kPerSide;

globe::PieceId piece(std::uint32_t column, std::uint32_t row, std::uint8_t patch = 3) {
    return {.patch = patch, .level = globe::PieceId::kFinest, .column = column, .row = row};
}

/// Land everywhere, or only where `is_known` says so.
struct Land {
    KeptGround::Source source = std::make_shared<int>(0);
    bool (*is_known)(const globe::PieceId&) = [](const globe::PieceId&) { return true; };

    KeptGround::Source operator()(const globe::PieceId& piece_id) const { return is_known(piece_id) ? source : nullptr; }
};

TEST(KeptTileTest, LiesInsideOnePiece) {
    EXPECT_EQ((KeptTile{0, 255, 0}.piece(3)), piece(0, 0));
    EXPECT_DOUBLE_EQ((KeptTile{0, 255, 0}.x_in_piece()), 127.5);
    EXPECT_EQ((KeptTile{8, 1, 3}.piece(3)), piece(1, 3));
    EXPECT_DOUBLE_EQ((KeptTile{8, 1, 3}.x_in_piece()), 0.0);
    EXPECT_EQ((KeptTile{3, 33, 0}.piece(3)), piece(1, 0));
    EXPECT_DOUBLE_EQ((KeptTile{3, 33, 0}.x_in_piece()), 4.0);
    EXPECT_FALSE((KeptTile{0, -1, 0}.piece(3).is_valid())) << "the patch is at its end";
}

TEST(KeptGroundTest, MakesWideRingsFirstAndNoTileTwice) {
    KeptGround ground;
    ground.move_to({piece(107, 99), 104.3F, 107.3F});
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
    ground.move_to({piece(100, 100), 0.0F, 0.0F});
    EXPECT_EQ(ground.renew(kAll, land).size(), kAll);
    EXPECT_TRUE(ground.renew(kAll, land).empty());
    ground.move_to({piece(100, 100), 0.5F, 0.0F});
    const auto next = ground.renew(kAll, land);
    EXPECT_EQ(next.size(), static_cast<std::size_t>(KeptTile::kPerSide) * 2);
}

TEST(KeptGroundTest, ReachesAsFarAsEverythingIsThere) {
    KeptGround ground;
    const Land land;
    ground.move_to({piece(100, 100), 10.0F, 10.0F});
    (void)ground.renew(0, land);
    EXPECT_DOUBLE_EQ(ground.reach(8), 0.0);
    constexpr std::size_t kOneRing = KeptTile::kPerSide * KeptTile::kPerSide;
    (void)ground.renew(kOneRing, land);
    EXPECT_GE(ground.reach(8), 7.5 * KeptTile::cells_of(8));
    EXPECT_DOUBLE_EQ(ground.reach(7), 0.0);
    (void)ground.renew(kAll, land);
    for (std::size_t ring = 0; ring < KeptTile::kRings; ++ring) {
        EXPECT_GE(ground.reach(ring), 7.5 * KeptTile::cells_of(ring));
        EXPECT_LE(ground.reach(ring), 8.0 * KeptTile::cells_of(ring));
    }
}

TEST(KeptGroundTest, WaitsForLandThatIsNotKnownYet) {
    KeptGround ground;
    ground.move_to({piece(100, 100), 64.0F, 64.0F});
    Land land{.is_known = [](const globe::PieceId& piece_id) { return piece_id == piece(100, 100); }};
    (void)ground.renew(kAll, land);
    EXPECT_GE(ground.reach(0), 3.75);
    EXPECT_DOUBLE_EQ(ground.reach(8), 64.0);
    land.is_known = [](const globe::PieceId&) { return true; };
    ground.look_again();
    EXPECT_FALSE(ground.renew(kAll, land).empty());
    EXPECT_GE(ground.reach(8), 7.5 * KeptTile::cells_of(8));
}

TEST(KeptGroundTest, MakesChangedLandAgainButShowsTheOldUntilThen) {
    KeptGround ground;
    Land land;
    ground.move_to({piece(100, 100), 0.0F, 0.0F});
    (void)ground.renew(kAll, land);
    const auto before = ground.reach(0);
    land.source = std::make_shared<int>(1);
    ground.look_again();
    EXPECT_EQ(ground.renew(10, land).size(), 10U);
    EXPECT_DOUBLE_EQ(ground.reach(0), before);
    EXPECT_EQ(ground.renew(kAll, land).size(), kAll - 10);
}

TEST(KeptGroundTest, BeginsAnewOnAnotherPatchOfTheBall) {
    KeptGround ground;
    const Land land;
    ground.move_to({piece(100, 100), 0.0F, 0.0F});
    EXPECT_EQ(ground.renew(kAll, land).size(), kAll);
    ground.move_to({piece(100, 100, 4), 0.0F, 0.0F});
    EXPECT_EQ(ground.renew(kAll, land).size(), kAll);
    EXPECT_TRUE(ground.renew(kAll, land).empty());
}

}  // namespace
}  // namespace vw::client
