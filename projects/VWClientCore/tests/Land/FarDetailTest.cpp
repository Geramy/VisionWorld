#include <VWClientCore/Land/FarDetail.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <functional>

namespace vw::client {
namespace {

constexpr globe::PieceId kTile{.patch = 3, .level = OverviewTile::kNear, .column = 70, .row = 900};
constexpr float kCellMetres = 8.0F;

/// `height` gives metres for each column and row.
OverviewTile land(const std::function<double(std::size_t, std::size_t)>& height) {
    std::vector<std::int32_t> heights;
    for (std::size_t i = 0; i < TerrainChunk::kSampleCount; ++i) {
        const auto metres = height(i % FarMesh::kPointsPerSide, i / FarMesh::kPointsPerSide);
        heights.push_back(static_cast<std::int32_t>(std::lround(metres / OverviewTile::height_unit(kTile.level))));
    }
    return {kTile, 1, std::move(heights)};
}

std::size_t cell_of_first_block(const OverviewTile& tile, std::size_t finest, float metres_away) {
    return FarDetail::cell_for(FarDetail::of(tile)[0], finest, kCellMetres, metres_away);
}

TEST(FarDetailTest, AnEvenSlopeNeedsOnlyTheWidestCells) {
    const auto slope = land([](std::size_t x, std::size_t z) { return 2.0 * static_cast<double>(x + z); });
    EXPECT_EQ(cell_of_first_block(slope, 1, 500.0F), 16U);
    EXPECT_EQ(cell_of_first_block(slope, 2, 3'000.0F), 16U);
}

TEST(FarDetailTest, ASinglePeakKeepsItsHeightUntilItIsSmallerThanAPixel) {
    const auto peak = land([](std::size_t x, std::size_t z) { return x == 5 && z == 7 ? 4.0 : 0.0; });
    const auto loss = FarDetail::of(peak)[0];
    EXPECT_FLOAT_EQ(loss[0].metres, 0.0F);
    EXPECT_NEAR(loss[1].metres, 4.0F, 0.1F);
    EXPECT_NEAR(loss[4].metres, 4.0F, 0.1F);
    // 4 m are a pixel 6.7 km away.
    EXPECT_EQ(cell_of_first_block(peak, 1, 6'000.0F), 1U);
    EXPECT_GT(cell_of_first_block(peak, 1, 8'000.0F), 1U);
    // All other blocks are flat.
    EXPECT_EQ(FarDetail::cell_for(FarDetail::of(peak)[1], 1, kCellMetres, 500.0F), 16U);
}

TEST(FarDetailTest, APeakOnTheEdgeCountsForTheBlocksOnBothSides) {
    const auto peak = land([](std::size_t x, std::size_t z) { return x == 16 && z == 7 ? 4.0 : 0.0; });
    const auto loss = FarDetail::of(peak);
    EXPECT_NEAR(loss[0][4].metres, 4.0F, 0.1F);
    EXPECT_NEAR(loss[1][4].metres, 4.0F, 0.1F);
}

TEST(FarDetailTest, SmallWavesKeepTheirLightAsLongAsTheyAreSeen) {
    // Too low to see their height, but steep enough for the light.
    const auto waves = land([](std::size_t x, std::size_t) { return x % 4 < 2 ? 0.0 : 0.5; });
    EXPECT_EQ(cell_of_first_block(waves, 1, 2'000.0F), 1U);
    // From here two cells are narrower than four pixels.
    EXPECT_EQ(cell_of_first_block(waves, 1, 7'000.0F), 2U);
}

TEST(FarDetailTest, NeverDrawsFinerThanTheDistanceAsksFor) {
    const auto peak = land([](std::size_t x, std::size_t z) { return x == 5 && z == 7 ? 400.0 : 0.0; });
    EXPECT_EQ(cell_of_first_block(peak, 2, 1'500.0F), 2U);
}

}  // namespace
}  // namespace vw::client
