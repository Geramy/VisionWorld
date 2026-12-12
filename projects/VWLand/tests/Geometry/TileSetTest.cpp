#include <VWLand/Geometry/TileSet.hpp>

#include <gtest/gtest.h>

#include <vector>

namespace vw::land {
namespace {

TEST(TileTest, ABorderBelongsToTheHigherTile) {
    EXPECT_EQ(Tile::containing({0, 0, wire::Vec3{15.999F, 0, 0}}), (Tile{0, 0}));
    EXPECT_EQ(Tile::containing({0, 0, wire::Vec3{16.0F, 0, 1023.99F}}), (Tile{1, 63}));
}

TEST(TileSetTest, RectanglesAreClippedToTheCity) {
    EXPECT_EQ(TileSet::rectangle({62, 63}, 5, 5).size(), 2U);
    EXPECT_EQ(TileSet::rectangle({-1, -1}, 3, 3).size(), 4U);
    EXPECT_EQ(TileSet::rectangle({-5, 0}, 0x7FFF'FFFF, 64), TileSet::whole_city());
    EXPECT_TRUE(TileSet::rectangle({3, 3}, -1, 4).empty());
    EXPECT_TRUE(TileSet::rectangle({64, 0}, 4, 4).empty());
    EXPECT_EQ(TileSet::whole_city().size(), Tile::kPerCity);
    EXPECT_EQ(TileSet::city_edge().size(), 252U);
}

TEST(TileSetTest, VisitsEachTileOnce) {
    const auto set = TileSet::rectangle({61, 2}, 3, 2);
    std::vector<Tile> tiles;
    set.for_each([&](const Tile& tile) { tiles.push_back(tile); });
    EXPECT_EQ(tiles, (std::vector<Tile>{{61, 2}, {62, 2}, {63, 2}, {61, 3}, {62, 3}, {63, 3}}));
    EXPECT_TRUE(set.contains({62, 3}));
    EXPECT_FALSE(set.contains({60, 3}));
}

TEST(TileSetTest, TheLeastIsASquareOf32Metres) {
    EXPECT_TRUE(TileSet::rectangle({4, 4}, 2, 2).is_wide_enough());
    EXPECT_FALSE(TileSet::rectangle({4, 4}, 1, 1).is_wide_enough());
    EXPECT_FALSE(TileSet::rectangle({4, 4}, 1, 64).is_wide_enough()) << "a strip";
    const auto with_a_tail = TileSet::rectangle({4, 4}, 2, 2) | TileSet::rectangle({6, 4}, 1, 1);
    EXPECT_FALSE(with_a_tail.is_wide_enough());
    const auto corner = TileSet::rectangle({4, 4}, 4, 2) | TileSet::rectangle({4, 4}, 2, 4);
    EXPECT_TRUE(corner.is_wide_enough());
    EXPECT_TRUE(TileSet::rectangle({62, 62}, 2, 2).is_wide_enough());
}

TEST(TileSetTest, RowsDoNotWrapAround) {
    const auto east = TileSet::rectangle({62, 0}, 2, 2);
    const auto west = TileSet::rectangle({0, 1}, 2, 2);
    EXPECT_FALSE((east | west).hangs_together());
    EXPECT_EQ(east.grown().size(), 4U + 2U + 2U);
}

TEST(TileSetTest, TouchingAtACornerIsNotHangingTogether) {
    const auto one = TileSet::rectangle({0, 0}, 2, 2);
    EXPECT_FALSE((one | TileSet::rectangle({2, 2}, 2, 2)).hangs_together());
    EXPECT_TRUE((one | TileSet::rectangle({2, 1}, 2, 2)).hangs_together());
    EXPECT_TRUE(TileSet::whole_city().hangs_together());
}

TEST(TileSetTest, ReachesOnlyWhatIsConnected) {
    const auto wall = TileSet::rectangle({0, 10}, 64, 1);
    const auto free = TileSet::whole_city() - wall;
    EXPECT_EQ(free.reached_from(TileSet::rectangle({5, 5}, 1, 1)), TileSet::rectangle({0, 0}, 64, 10));
    EXPECT_TRUE(free.reached_from(wall).empty());
}

}  // namespace
}  // namespace vw::land
