#include <VWShared/Terrain/OverviewTileId.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <limits>

namespace vw {
namespace {

constexpr auto kFirstSector = std::numeric_limits<std::int32_t>::min();
constexpr auto kLastSector = std::numeric_limits<std::int32_t>::max();

TEST(OverviewTileIdTest, NearTilesAreSectorsAndFarOnesAreEightByEight) {
    const wire::WorldPosition place{-1, 9, wire::Vec3{1000, 0, 3}};
    EXPECT_EQ(OverviewTileId::containing(OverviewTileId::kNear, place),
              (OverviewTileId{OverviewTileId::kNear, -1, 9}));
    EXPECT_EQ(OverviewTileId::containing(OverviewTileId::kFar, place),
              (OverviewTileId{OverviewTileId::kFar, -1, 1}));
}

TEST(OverviewTileIdTest, TheCornerLiesInsideItsTileUpToTheEndOfTheWorld) {
    for (const auto level : {OverviewTileId::kNear, OverviewTileId::kFar}) {
        for (const auto sector : {kFirstSector, -9, -8, -1, 0, 7, 8, kLastSector}) {
            const auto id =
                OverviewTileId::containing(level, {sector, sector, wire::Vec3{512, 0, 512}});
            EXPECT_TRUE(id.is_valid()) << sector;
            EXPECT_EQ(OverviewTileId::containing(level, id.corner()), id) << sector;
        }
        const auto last = OverviewTileId::containing(level, {kLastSector, kFirstSector, {}});
        EXPECT_FALSE((OverviewTileId{level, last.x + 1, last.z}.is_valid()));
        EXPECT_FALSE((OverviewTileId{level, last.x, last.z - 1}.is_valid()));
    }
    EXPECT_FALSE((OverviewTileId{4, 0, 0}.is_valid()));
    EXPECT_FALSE((OverviewTileId{255, 0, 0}.is_valid()));
}

}  // namespace
}  // namespace vw
