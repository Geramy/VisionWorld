#include <VWClientCore/Land/WaterMesh.hpp>

#include <gtest/gtest.h>

#include <memory>

namespace vw::client {
namespace {

constexpr auto kSide = TerrainChunk::kSamplesPerSide;

/// Heights that rise by 10 cm from sample to sample to the east, and water at `level`.
template <typename Land>
Land slope_under(typename std::conditional_t<std::is_same_v<Land, TerrainChunk>, TerrainChunkId,
                                             OverviewTileId> id,
                 std::size_t water_side, std::int32_t level) {
    std::vector<std::int32_t> heights;
    for (std::size_t i = 0; i < TerrainChunk::kSampleCount; ++i) {
        heights.push_back(static_cast<std::int32_t>(i % kSide) * 10);
    }
    return {id, 1, std::move(heights),
            std::make_shared<const WaterSheet>(
                water_side, std::vector<std::int32_t>(water_side * water_side, level))};
}

TEST(WaterMeshTest, EndsWhereTheLandRisesAboveTheWater) {
    const WaterMesh mesh{
        slope_under<TerrainChunk>(TerrainChunkId{}, TerrainChunk::kWaterSamplesPerSide, 200)};
    // The land is at 2 m after 20 m, so 5 cells of 4 m are wet in each of 32 rows.
    ASSERT_EQ(mesh.points().size(), 5U * 32U * 6U);
    for (const auto& point : mesh.points()) {
        EXPECT_EQ(point.height, 2.0F);
        EXPECT_LE(point.x, 20.0F);
    }
}

TEST(WaterMeshTest, KnowsWhichBlockOfATileItsPointsAreIn) {
    const WaterMesh mesh{slope_under<OverviewTile>(OverviewTileId{.level = OverviewTileId::kNear},
                                                   kSide, 200)};
    const auto& starts = mesh.starts();
    EXPECT_EQ(starts.back(), mesh.points().size());
    EXPECT_EQ(starts[1], 16U * 16U * 6U);
    EXPECT_EQ(starts[2] - starts[1], 4U * 16U * 6U);
    EXPECT_EQ(starts[3], starts[2]);
    EXPECT_EQ(mesh.points()[starts[8]].z, 128.0F);
}

TEST(WaterMeshTest, IsEmptyWithoutRivers) {
    const std::vector<std::int32_t> low(TerrainChunk::kSampleCount, -5'000);
    EXPECT_TRUE(WaterMesh{TerrainChunk({}, 1, low)}.points().empty());
    const WaterMesh mouth{TerrainChunk(
        {}, 1, low,
        std::make_shared<const WaterSheet>(TerrainChunk::kWaterSamplesPerSide,
                                           std::vector<std::int32_t>(33 * 33, -1'800)))};
    EXPECT_TRUE(mouth.points().empty()) << "the sea is there already";
}

}  // namespace
}  // namespace vw::client
