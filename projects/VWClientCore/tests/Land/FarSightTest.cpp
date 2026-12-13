#include <VWClientCore/Land/FarSight.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <limits>

namespace vw::client {
namespace {

constexpr auto kLastSector = std::numeric_limits<std::int32_t>::max();

TEST(FarSightTest, SeesTheNearestFirstAndNotTooMuch) {
    const wire::WorldPosition here{3, -2, wire::Vec3{500, 0, 600}};
    const auto tiles = FarSight::tiles_around(here);
    EXPECT_GT(tiles.size(), 30U);
    EXPECT_LT(tiles.size(), 80U);
    EXPECT_EQ(tiles.front(), OverviewTileId::containing(OverviewTileId::kFar, here));
    const auto first_near = std::ranges::find(tiles, OverviewTileId::kNear, &OverviewTileId::level);
    ASSERT_NE(first_near, tiles.end());
    EXPECT_EQ(*first_near, OverviewTileId::containing(OverviewTileId::kNear, here));
}

TEST(FarSightTest, KnowsNoTileBeyondTheEdgeOfTheWorld) {
    const wire::WorldPosition corner{kLastSector, kLastSector, wire::Vec3{1'000, 0, 1'000}};
    const auto tiles = FarSight::tiles_around(corner);
    EXPECT_FALSE(tiles.empty());
    EXPECT_TRUE(std::ranges::all_of(tiles, &OverviewTileId::is_valid));
}

}  // namespace
}  // namespace vw::client
