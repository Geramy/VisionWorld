#include <VWClientCore/Map/TileBounds.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using land::Tile;
using land::TileSet;

TEST(TileBoundsTest, HoldAllTiles) {
    const auto corner = TileSet::rectangle({.x = 3, .z = 40}, 2, 5);
    const auto other = TileSet::rectangle({.x = 60, .z = 10}, 1, 1);
    EXPECT_EQ(TileBounds::of(corner | other),
              (TileBounds{{.x = 3, .z = 10}, {.x = 60, .z = 44}}));
    EXPECT_EQ(TileBounds::of(TileSet::whole_city()), (TileBounds{{.x = 0, .z = 0}, {.x = 63, .z = 63}}));
}

TEST(TileBoundsTest, NoTilesHaveNone) {
    EXPECT_FALSE(TileBounds::of(TileSet{}));
}

}  // namespace
}  // namespace vw::client
