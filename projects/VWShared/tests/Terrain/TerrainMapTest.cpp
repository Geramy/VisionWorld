#include <VWShared/Terrain/TerrainMap.hpp>

#include <gtest/gtest.h>

#include <stdexcept>

namespace vw {
namespace {

/// Rises 1 cm per metre to the east and 3 cm per metre to the south.
std::shared_ptr<const TerrainChunk> slope(const TerrainChunkId& id, std::int32_t start = 0) {
    std::vector<std::int32_t> heights;
    for (std::size_t z = 0; z < TerrainChunk::kSamplesPerSide; ++z) {
        for (std::size_t x = 0; x < TerrainChunk::kSamplesPerSide; ++x) {
            heights.push_back(start + static_cast<std::int32_t>(x + 3 * z));
        }
    }
    return std::make_shared<const TerrainChunk>(id, 1, std::move(heights));
}

TEST(TerrainMapTest, AnswersAnywhereOnKnownLand) {
    TerrainMap map;
    map.put(slope({7, -1}));
    EXPECT_NEAR(*map.height_at({0, -1, wire::Vec3{896.25F, 50, 896.5F}}), 0.0175F, 1e-5F);
    EXPECT_NEAR(*map.height_at({0, -1, wire::Vec3{1023.75F, 50, 1023.75F}}), 5.11F, 1e-4F);
    EXPECT_FALSE(map.height_at({1, -1, wire::Vec3{0, 0, 1000}}));

    map.put(slope({7, -1}, 100));
    EXPECT_EQ(map.size(), 1U);
    EXPECT_NEAR(*map.height_at({0, -1, wire::Vec3{896, 0, 896}}), 1.0F, 1e-5F);
    map.remove({7, -1});
    EXPECT_FALSE(map.height_at({0, -1, wire::Vec3{896, 0, 896}}));
}

TEST(TerrainMapTest, TheGroundIsTheTwoTrianglesOfEachSquareMetre) {
    std::vector<std::int32_t> heights(TerrainChunk::kSampleCount);
    heights[0] = 100;
    const TerrainChunk chunk{{}, 1, heights};
    EXPECT_FLOAT_EQ(chunk.height_at(0, 0), 1.0F);
    EXPECT_FLOAT_EQ(chunk.height_at(0.25F, 0.25F), 0.5F);
    EXPECT_FLOAT_EQ(chunk.height_at(0.5F, 0.5F), 0.0F);
    EXPECT_FLOAT_EQ(chunk.height_at(0.75F, 0.75F), 0.0F);
}

TEST(TerrainMapTest, AChunkRefusesWrongHeights) {
    EXPECT_THROW(TerrainChunk({}, 1, {1, 2, 3}), std::invalid_argument);
    std::vector<std::int32_t> heights(TerrainChunk::kSampleCount);
    heights.back() = TerrainChunk::kMaxHeightCentimetres + 1;
    EXPECT_THROW(TerrainChunk({}, 1, heights), std::invalid_argument);
}

}  // namespace
}  // namespace vw
