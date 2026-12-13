#include <VWServer/Land/ChangedLand.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <vector>

namespace vw::server {
namespace {

using globe::PieceId;

std::shared_ptr<const TerrainChunk> chunk_at(const PieceId& id, std::uint32_t version = 2) {
    return std::make_shared<const TerrainChunk>(
        id, version, std::vector<std::int32_t>(TerrainChunk::kSampleCount, 100));
}

PieceId finest(std::uint32_t column, std::uint32_t row, std::uint8_t patch = 0) {
    return {.patch = patch, .level = PieceId::kFinest, .column = column, .row = row};
}

TEST(ChangedLandTest, FindsAChunkUnderTheTilesThatShowIt) {
    for (const auto& id : {finest(0, 0), finest(7, 63), finest(8, 64, 5), finest(16'383, 16'376, 2)}) {
        ChangedLand land;
        land.put(chunk_at(id));
        for (const auto level : {OverviewTile::kNear, OverviewTile::kFar}) {
            const auto tile = id.within(level);
            EXPECT_TRUE(land.under(tile).chunks.contains(id)) << id.column << ", " << id.row;
            for (const auto& neighbour : tile.neighbours()) {
                EXPECT_TRUE(land.under(neighbour).chunks.empty());
            }
        }
    }
}

TEST(ChangedLandTest, CountsEveryChangeAndKeepsTheLast) {
    ChangedLand land;
    const auto last = chunk_at(finest(3, 4), 3);
    land.put(chunk_at(finest(3, 4)));
    land.put(last);
    land.put(chunk_at(finest(40, 4)));

    const auto& near = land.under(finest(3, 4).within(OverviewTile::kNear));
    EXPECT_EQ(near.change_count, 2U);
    EXPECT_EQ(near.chunks.size(), 1U);
    EXPECT_EQ(near.chunks.at(finest(3, 4)), last);
    const auto& far = land.under(finest(3, 4).within(OverviewTile::kFar));
    EXPECT_EQ(far.change_count, 3U);
    EXPECT_EQ(far.chunks.size(), 2U);
}

TEST(ChangedLandTest, NothingChangedElsewhere) {
    ChangedLand land;
    land.put(chunk_at(finest(0, 0)));
    EXPECT_EQ(land.under(finest(40, 40).within(OverviewTile::kNear)).change_count, 0U);
}

}  // namespace
}  // namespace vw::server
