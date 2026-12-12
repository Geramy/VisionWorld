#include <VWBot/Land/LandCheck.hpp>

#include <algorithm>

namespace vw::bot {
namespace {

constexpr auto kLast = TerrainChunk::kSamplesPerSide - 1;

bool meets_eastern(const TerrainChunk& chunk, const TerrainChunk& east) {
    for (std::size_t z = 0; z <= kLast; ++z) {
        if (chunk.sample(kLast, z) != east.sample(0, z)) {
            return false;
        }
    }
    return true;
}

bool meets_southern(const TerrainChunk& chunk, const TerrainChunk& south) {
    return std::ranges::equal(chunk.heights().last(TerrainChunk::kSamplesPerSide),
                              south.heights().first(TerrainChunk::kSamplesPerSide));
}

}  // namespace

std::size_t LandCheck::count_gaps(const TerrainMap& land) {
    std::size_t gaps = 0;
    for (const auto& [id, chunk] : land) {
        const auto east = land.find({id.x + 1, id.z});
        const auto south = land.find({id.x, id.z + 1});
        gaps += east && !meets_eastern(*chunk, *east) ? 1 : 0;
        gaps += south && !meets_southern(*chunk, *south) ? 1 : 0;
    }
    return gaps;
}

std::size_t LandCheck::count_differences(const TerrainMap& a, const TerrainMap& b) {
    return static_cast<std::size_t>(std::ranges::count_if(a, [&](const auto& entry) {
        const auto& [id, chunk] = entry;
        const auto other = b.find(id);
        return other && other->version() == chunk->version() &&
               !std::ranges::equal(other->heights(), chunk->heights());
    }));
}

bool LandCheck::surrounds(const TerrainMap& land, const wire::WorldPosition& position) {
    const auto centre = TerrainChunkId::containing(position);
    for (auto z = centre.z - kNearChunks; z <= centre.z + kNearChunks; ++z) {
        for (auto x = centre.x - kNearChunks; x <= centre.x + kNearChunks; ++x) {
            if (const TerrainChunkId id{x, z}; id.is_valid() && !land.find(id)) {
                return false;
            }
        }
    }
    return true;
}

}  // namespace vw::bot
