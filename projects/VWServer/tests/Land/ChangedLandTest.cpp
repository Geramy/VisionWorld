#include <VWServer/Land/ChangedLand.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <vector>

namespace vw::server {
namespace {

std::shared_ptr<const TerrainChunk> chunk_at(const TerrainChunkId& id, std::uint32_t version = 2) {
    return std::make_shared<const TerrainChunk>(
        id, version, std::vector<std::int32_t>(TerrainChunk::kSampleCount, 100));
}

OverviewTileId tile_over(std::uint8_t level, const TerrainChunkId& chunk) {
    return OverviewTileId::containing(level, chunk.corner());
}

TEST(ChangedLandTest, FindsAChunkUnderTheTilesThatShowIt) {
    for (const auto& id : {TerrainChunkId{0, 0}, TerrainChunkId{7, 63}, TerrainChunkId{8, 64},
                           TerrainChunkId{-1, -8}, TerrainChunkId{-9, -65}}) {
        ChangedLand land;
        land.put(chunk_at(id));
        for (const auto level : {OverviewTileId::kNear, OverviewTileId::kFar}) {
            const auto tile = tile_over(level, id);
            EXPECT_TRUE(land.under(tile).chunks.contains(id)) << id.x << ", " << id.z;
            EXPECT_TRUE(land.under({level, tile.x + 1, tile.z}).chunks.empty());
            EXPECT_TRUE(land.under({level, tile.x, tile.z - 1}).chunks.empty());
        }
    }
}

TEST(ChangedLandTest, CountsEveryChangeAndKeepsTheLast) {
    ChangedLand land;
    const auto last = chunk_at({3, 4}, 3);
    land.put(chunk_at({3, 4}));
    land.put(last);
    land.put(chunk_at({40, 4}));

    const auto& near = land.under({OverviewTileId::kNear, 0, 0});
    EXPECT_EQ(near.change_count, 2U);
    EXPECT_EQ(near.chunks.size(), 1U);
    EXPECT_EQ(near.chunks.at({3, 4}), last);
    const auto& far = land.under({OverviewTileId::kFar, 0, 0});
    EXPECT_EQ(far.change_count, 3U);
    EXPECT_EQ(far.chunks.size(), 2U);
}

TEST(ChangedLandTest, NothingChangedElsewhere) {
    ChangedLand land;
    land.put(chunk_at({0, 0}));
    EXPECT_EQ(land.under({OverviewTileId::kNear, 5, 5}).change_count, 0U);
}

}  // namespace
}  // namespace vw::server
