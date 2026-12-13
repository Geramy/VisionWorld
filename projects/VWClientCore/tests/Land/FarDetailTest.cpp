#include <VWClientCore/Land/FarDetail.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <functional>

namespace vw::client {
namespace {

constexpr globe::PieceId kTile{.patch = 3, .level = OverviewTile::kNear, .column = 70, .row = 900};

/// `height` gives metres for each column and row.
OverviewTile land(const std::function<double(std::size_t, std::size_t)>& height) {
    std::vector<std::int32_t> heights;
    for (std::size_t i = 0; i < TerrainChunk::kSampleCount; ++i) {
        const auto metres = height(i % FarMesh::kPointsPerSide, i / FarMesh::kPointsPerSide);
        heights.push_back(static_cast<std::int32_t>(std::lround(metres / OverviewTile::height_unit(kTile.level))));
    }
    return {kTile, 1, std::move(heights)};
}

TEST(FarDetailTest, AnEvenSlopeNeedsOnlyTheWidestCells) {
    const auto slope = FarDetail::of(land([](std::size_t x, std::size_t z) { return 2.0 * static_cast<double>(x + z); }));
    EXPECT_EQ(FarDetail::cell_for(slope[0], 500.0F), 16U);
    EXPECT_EQ(FarDetail::cell_for(slope[0], 3'000.0F), 16U);
    // The air between land and eye is worked out at the corners.
    EXPECT_LT(FarDetail::cell_for(slope[0], 300.0F), 16U);
    EXPECT_EQ(FarDetail::cell_for(slope[0], 0.0F), 1U);
}

TEST(FarDetailTest, ASinglePeakKeepsItsHeightUntilItIsSmallerThanHalfAPixel) {
    const auto peak = FarDetail::of(land([](std::size_t x, std::size_t z) { return x == 5 && z == 7 ? 24.0 : 20.0; }));
    // 4 m are half a pixel 14.5 km away.
    EXPECT_NEAR(peak[0][2], 14'500.0F, 300.0F);
    EXPECT_NEAR(peak[0][4], 14'500.0F, 300.0F);
    // So wide they have always been.
    EXPECT_EQ(FarDetail::cell_for(peak[0], 2'000.0F), 2U);
    // All other blocks are flat.
    EXPECT_EQ(FarDetail::cell_for(peak[1], 1'000.0F), 16U);
}

TEST(FarDetailTest, APeakOnTheEdgeCountsForTheBlocksOnBothSides) {
    const auto peak = FarDetail::of(land([](std::size_t x, std::size_t z) { return x == 16 && z == 7 ? 24.0 : 20.0; }));
    EXPECT_NEAR(peak[0][4], 14'500.0F, 300.0F);
    EXPECT_NEAR(peak[1][4], 14'500.0F, 300.0F);
}

TEST(FarDetailTest, AShoreMovesLessThanTheLand) {
    // A single place half a metre above the land around it, once far from the sea and once as an island.
    const auto bump = [](double level) {
        return FarDetail::of(land([=](std::size_t x, std::size_t z) { return x == 5 && z == 7 ? level + 0.5 : level; }))[0][4];
    };
    EXPECT_GT(bump(-0.25), 3.0F * bump(20.0));
}

TEST(FarDetailTest, KnowsHowFarItIsToTheNextChange) {
    const FarDetail::Block block{0.0F, 1'000.0F, 3'000.0F, 2'500.0F, 9'000.0F};
    EXPECT_EQ(FarDetail::cell_for(block, 900.0F), 1U);
    EXPECT_EQ(FarDetail::cell_for(block, 1'100.0F), 2U);
    EXPECT_EQ(FarDetail::cell_for(block, 2'600.0F), 8U);
    EXPECT_EQ(FarDetail::cell_for(block, 9'000.0F), 16U);
    EXPECT_FLOAT_EQ(FarDetail::way_left(block, 900.0F), 100.0F);
    EXPECT_FLOAT_EQ(FarDetail::way_left(block, 2'600.0F), 100.0F);
    EXPECT_FLOAT_EQ(FarDetail::way_left(block, 12'000.0F), 3'000.0F);
}

}  // namespace
}  // namespace vw::client
