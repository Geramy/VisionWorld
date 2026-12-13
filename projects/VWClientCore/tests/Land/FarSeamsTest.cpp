#include <VWClientCore/Land/FarSeams.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <set>
#include <vector>

namespace vw::client {
namespace {

using Side = FarSeams::Side;

class FarSeamsTest : public testing::Test {
protected:
    FarSeamsTest() { std::ranges::fill(table_, std::uint8_t{4}); }

    std::uint8_t& at(std::size_t column, std::size_t row) {
        return table_[FarSeams::place_of(row * FarMesh::kBlocksPerSide + column)];
    }
    std::vector<FarSeams::Skirt> skirts() const {
        std::vector<FarSeams::Skirt> all;
        FarSeams::each_skirt(table_, [&](const FarSeams::Skirt& skirt) { all.push_back(skirt); });
        return all;
    }

    FarSeams::Table table_{};
};

TEST_F(FarSeamsTest, NothingHangsWhereAllCellsAreKnown) {
    at(3, 3) = 16;
    at(4, 3) = 1;
    EXPECT_TRUE(skirts().empty());
}

TEST_F(FarSeamsTest, DeepSkirtsHangAllAroundFinerLand) {
    at(3, 5) = FarSeams::Finer;
    at(2, 5) = 8;
    const auto found = skirts();
    ASSERT_EQ(found.size(), 4U);
    EXPECT_TRUE(std::ranges::all_of(found, &FarSeams::Skirt::is_deep));
    const auto left = std::ranges::find(found, 5 * 8 + 2, &FarSeams::Skirt::block);
    ASSERT_NE(left, found.end());
    EXPECT_EQ(left->side, Side::HighX);
    EXPECT_EQ(left->cell, 8);
    EXPECT_EQ(std::ranges::find(found, 4 * 8 + 3, &FarSeams::Skirt::block)->side, Side::HighZ);
    EXPECT_EQ(std::ranges::find(found, 6 * 8 + 3, &FarSeams::Skirt::block)->side, Side::LowZ);
}

TEST_F(FarSeamsTest, ASideBesideUnknownLandHasShallowOnes) {
    for (std::size_t i = 0; i < FarMesh::kBlocksPerSide; ++i) {
        table_[FarSeams::pair_at(Side::LowX, i).beyond] = FarSeams::Other;
    }
    at(0, 2) = FarSeams::Nothing;
    const auto found = skirts();
    EXPECT_EQ(found.size(), 7U);
    for (const auto& skirt : found) {
        EXPECT_EQ(skirt.side, Side::LowX);
        EXPECT_EQ(skirt.block % 8, 0);
        EXPECT_FALSE(skirt.is_deep);
    }
}

TEST_F(FarSeamsTest, TheSidesOfTwoTilesFitTogether) {
    std::set<std::size_t> beyond;
    for (const auto side : {Side::LowZ, Side::HighZ, Side::LowX, Side::HighX}) {
        EXPECT_EQ(FarSeams::opposite(FarSeams::opposite(side)), side);
        for (std::size_t i = 0; i < FarMesh::kBlocksPerSide; ++i) {
            const auto pair = FarSeams::pair_at(side, i);
            beyond.insert(pair.beyond);
            const auto across = FarSeams::pair_at(FarSeams::opposite(side), i).within;
            // In the same row or column of the next tile, at the other end.
            const auto apart = across > pair.within ? across - pair.within : pair.within - across;
            EXPECT_EQ(apart, side == Side::LowZ || side == Side::HighZ ? 70U : 7U);
        }
    }
    EXPECT_EQ(beyond.size(), 32U);
}

}  // namespace
}  // namespace vw::client
