#pragma once

#include <VWShared/Terrain/TerrainChunkId.hpp>

#include <cstdint>
#include <vector>

namespace vw {

/// Which chunks a player sees. The land beyond is seen as tiles; see OverviewTile.
class ChunkSight {
public:
    /// In chunks.
    static constexpr std::int64_t kRadius = 4;

    /// The steps from the chunk of the player to every chunk in sight, the nearest first.
    [[nodiscard]] static const std::vector<TerrainChunkId>& steps();

    /// A player keeps land for one chunk further than they see, so that walking to and fro
    /// over an edge brings nothing again.
    [[nodiscard]] static bool keeps(const TerrainChunkId& chunk, const TerrainChunkId& player);
};

}  // namespace vw
