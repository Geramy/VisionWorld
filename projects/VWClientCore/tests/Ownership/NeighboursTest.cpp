#include <VWClientCore/Ownership/Neighbours.hpp>

#include "DividedCity.hpp"

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using land::TileSet;

constexpr AreaId kMiddle{2};
constexpr AreaId kOther{3};

TEST(NeighboursTest, KnowsOnWhichSideTheyAre) {
    const auto middle = TileSet::rectangle({.x = 8, .z = 8}, 4, 4);
    const auto beside = [&](const TileSet& tiles) {
        const auto city = DividedCity::with({{kMiddle, middle}, {kOther, tiles}});
        for (const auto& one : Neighbours::to_join(city, kMiddle)) {
            if (one.area == kOther) {
                return std::optional{one.side};
            }
        }
        return std::optional<Neighbours::Side>{};
    };
    EXPECT_EQ(beside(TileSet::rectangle({.x = 8, .z = 4}, 4, 4)), Neighbours::Side::North);
    EXPECT_EQ(beside(TileSet::rectangle({.x = 12, .z = 8}, 4, 4)), Neighbours::Side::East);
    EXPECT_EQ(beside(TileSet::rectangle({.x = 8, .z = 12}, 4, 4)), Neighbours::Side::South);
    EXPECT_EQ(beside(TileSet::rectangle({.x = 4, .z = 8}, 4, 4)), Neighbours::Side::West);
    EXPECT_FALSE(beside(TileSet::rectangle({.x = 12, .z = 12}, 4, 4))) << "only the corners touch";
}

TEST(NeighboursTest, LeavesOutOtherOwnersAndRoads) {
    const auto middle = TileSet::rectangle({.x = 0, .z = 0}, 4, 4);
    const auto city = DividedCity::with({{kMiddle, middle},
                                         {kOther, TileSet::rectangle({.x = 4, .z = 0}, 4, 4), 1},
                                         {AreaId{4}, TileSet::rectangle({.x = 0, .z = 4}, 4, 4), 0, true}});
    EXPECT_TRUE(Neighbours::to_join(city, kMiddle).empty());
    EXPECT_TRUE(Neighbours::to_join({}, kMiddle).empty());
}

}  // namespace
}  // namespace vw::client
