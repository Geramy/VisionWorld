#include <VWClientCore/Ownership/ParcelCuts.hpp>

#include "DividedCity.hpp"

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using land::TileSet;

std::vector<std::int32_t> sizes(const std::vector<ParcelCuts::Cut>& cuts) {
    std::vector<std::int32_t> metres;
    for (const auto& cut : cuts) {
        metres.push_back(cut.metres);
    }
    return metres;
}

TEST(ParcelCutsTest, OffersAllSizesInAnOpenCity) {
    const auto cuts = ParcelCuts::around(DividedCity::with({}), {.x = 21, .z = 9});
    EXPECT_EQ(sizes(cuts), (std::vector<std::int32_t>{32, 64, 128, 256}));
    EXPECT_EQ(cuts[1].piece, TileSet::rectangle({.x = 20, .z = 8}, 4, 4));
    for (const auto& cut : cuts) {
        EXPECT_TRUE(cut.piece.contains({.x = 21, .z = 9}));
    }
}

TEST(ParcelCutsTest, LeavesNoPieceThatIsTooNarrowOrTornApart) {
    const AreaId parcel{2};
    const auto square = DividedCity::with({{parcel, TileSet::rectangle({.x = 8, .z = 8}, 4, 4)}});
    EXPECT_EQ(sizes(ParcelCuts::around(square, {.x = 9, .z = 9})), std::vector<std::int32_t>{32});
    const auto strip = DividedCity::with({{parcel, TileSet::rectangle({.x = 8, .z = 8}, 6, 2)}});
    EXPECT_TRUE(ParcelCuts::around(strip, {.x = 10, .z = 8}).empty()) << "the middle of it";
    EXPECT_EQ(ParcelCuts::around(strip, {.x = 8, .z = 8}).size(), 1U);
    const auto smallest = DividedCity::with({{parcel, TileSet::rectangle({.x = 8, .z = 8}, 2, 2)}});
    EXPECT_TRUE(ParcelCuts::around(smallest, {.x = 8, .z = 8}).empty());
}

TEST(ParcelCutsTest, HasNothingToCutFromFreeLand) {
    EXPECT_TRUE(ParcelCuts::around({}, {.x = 8, .z = 8}).empty());
}

}  // namespace
}  // namespace vw::client
