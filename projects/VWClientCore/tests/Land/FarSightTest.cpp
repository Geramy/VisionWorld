#include <VWClientCore/Land/FarSight.hpp>

#include "../World/Cities.hpp"

#include <VWShared/Terrain/LandSpot.hpp>

#include <gtest/gtest.h>

#include <algorithm>

namespace vw::client {
namespace {

TEST(FarSightTest, SeesTheNearestFirstAndNotTooMuch) {
    const wire::WorldPosition here = kCities.place(3, -2, {500, 0, 600});
    const auto tiles = FarSight::tiles_around(here);
    EXPECT_GT(tiles.size(), 30U);
    EXPECT_LT(tiles.size(), 80U);
    EXPECT_EQ(tiles.front(), LandSpot::at(here, OverviewTile::kFar).piece);
    const auto first_near = std::ranges::find(tiles, OverviewTile::kNear, &globe::PieceId::level);
    ASSERT_NE(first_near, tiles.end());
    EXPECT_EQ(*first_near, LandSpot::at(here, OverviewTile::kNear).piece);
}

TEST(FarSightTest, SeesAsMuchEverywhereOnThePlanet) {
    for (const globe::Vector up : {globe::Vector{0, 1, 0}, {0, -1, 0}, {1, 1, 1}, {-1, 0.2, 0}, {0.3, 0.9, -1}}) {
        const auto tiles = FarSight::tiles_around(position_of(globe::Place::above(up, 0.0)));
        EXPECT_GT(tiles.size(), 30U);
        EXPECT_LT(tiles.size(), 120U);
        EXPECT_TRUE(std::ranges::all_of(tiles, &globe::PieceId::is_valid));
    }
}

}  // namespace
}  // namespace vw::client
