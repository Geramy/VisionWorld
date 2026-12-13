#include <VWClientCore/Land/WaterMesh.hpp>

#include <gtest/gtest.h>

#include <memory>

namespace vw::client {
namespace {

constexpr auto kSide = TerrainChunk::kSamplesPerSide;
constexpr globe::PieceId kChunk{.level = globe::PieceId::kFinest};
constexpr globe::PieceId kTile{.level = OverviewTile::kNear};

/// Heights that rise by 10 cm from sample to sample to the east, and water at `level`.
template <typename Land>
Land slope_under(const globe::PieceId& id, std::int32_t level) {
    constexpr auto kWaterSide = TerrainChunk::kWaterSamplesPerSide;
    std::vector<std::int32_t> heights;
    for (std::size_t i = 0; i < TerrainChunk::kSampleCount; ++i) {
        heights.push_back(static_cast<std::int32_t>(i % kSide) * 10);
    }
    return {id, 1, std::move(heights),
            std::make_shared<const WaterSheet>(
                kWaterSide, std::vector<std::int32_t>(kWaterSide * kWaterSide, level))};
}

TEST(WaterMeshTest, EndsWhereTheLandRisesAboveTheWater) {
    const WaterMesh mesh{
        slope_under<TerrainChunk>(kChunk, 200)};
    // The land is at 2 m after 20 samples, so 5 cells of 4 are wet in each of 32 rows.
    ASSERT_EQ(mesh.points().size(), 5U * 32U * 6U);
    for (const auto& point : mesh.points()) {
        EXPECT_EQ(point.height, 2.0F);
        EXPECT_LE(point.x, 20.0 * kChunk.cell_metres() + 0.01);
    }
}

TEST(WaterMeshTest, KnowsWhichBlockOfATileItsPointsAreIn) {
    const WaterMesh mesh{slope_under<OverviewTile>(kTile, 200)};
    const auto& starts = mesh.starts();
    EXPECT_EQ(starts.back(), mesh.points().size());
    // Again 5 of 4 land cells each, and 4 in a block.
    EXPECT_EQ(starts[1], 4U * 4U * 6U);
    EXPECT_EQ(starts[2] - starts[1], 1U * 4U * 6U);
    EXPECT_EQ(starts[3], starts[2]);
    EXPECT_NEAR(mesh.points()[starts[8]].z, 16.0 * kTile.cell_metres(), 0.01);
}

TEST(WaterMeshTest, IsEmptyWithoutRivers) {
    const std::vector<std::int32_t> low(TerrainChunk::kSampleCount, -5'000);
    EXPECT_TRUE(WaterMesh{TerrainChunk(kChunk, 1, low)}.points().empty());
    const WaterMesh mouth{TerrainChunk(
        kChunk, 1, low,
        std::make_shared<const WaterSheet>(TerrainChunk::kWaterSamplesPerSide,
                                           std::vector<std::int32_t>(33 * 33, 0)))};
    EXPECT_TRUE(mouth.points().empty()) << "the sea is there already";
}

}  // namespace
}  // namespace vw::client
