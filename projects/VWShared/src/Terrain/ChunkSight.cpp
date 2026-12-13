#include <VWShared/Terrain/ChunkSight.hpp>

#include <algorithm>
#include <cstdlib>

namespace vw {
namespace {

std::int64_t distance_squared(const TerrainChunkId& a, const TerrainChunkId& b) {
    return (a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z);
}

constexpr auto kSeen = ChunkSight::kRadius * (ChunkSight::kRadius + 1);
constexpr auto kKept = (ChunkSight::kRadius + 1) * (ChunkSight::kRadius + 2);

std::vector<TerrainChunkId> steps_by_distance() {
    std::vector<TerrainChunkId> steps;
    for (auto z = -ChunkSight::kRadius; z <= ChunkSight::kRadius; ++z) {
        for (auto x = -ChunkSight::kRadius; x <= ChunkSight::kRadius; ++x) {
            if (distance_squared({x, z}, {}) <= kSeen) {
                steps.push_back({x, z});
            }
        }
    }
    std::ranges::stable_sort(steps, {}, [](const auto& step) { return distance_squared(step, {}); });
    return steps;
}

}  // namespace

const std::vector<TerrainChunkId>& ChunkSight::steps() {
    static const auto kSteps = steps_by_distance();
    return kSteps;
}

bool ChunkSight::keeps(const TerrainChunkId& chunk, const TerrainChunkId& player) {
    // The square of the way across the whole world does not fit 64 bits.
    return std::abs(chunk.x - player.x) <= kRadius + 1 &&
           std::abs(chunk.z - player.z) <= kRadius + 1 && distance_squared(chunk, player) <= kKept;
}

}  // namespace vw
