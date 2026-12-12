#include <VWServer/Land/LandOverviews.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <utility>
#include <vector>

namespace vw::server {
namespace {

/// How many chunks lie along one side of a tile.
std::int64_t chunks_along(const OverviewTileId& tile) {
    return tile.step_metres();
}

bool covers(const OverviewTileId& tile, const TerrainChunkId& chunk) {
    const auto side = chunks_along(tile);
    const auto x = chunk.x - tile.x * side;
    const auto z = chunk.z - tile.z * side;
    return x >= 0 && x < side && z >= 0 && z < side;
}

/// Takes over the heights of a chunk that someone changed, its edges included.
void lay_over(std::vector<std::int32_t>& heights, const OverviewTileId& tile,
              const TerrainChunk& chunk) {
    const auto step = static_cast<std::size_t>(tile.step_metres());
    const auto per_chunk = static_cast<std::size_t>(TerrainChunkId::kSizeMetres) / step;
    const auto side = chunks_along(tile);
    const auto left = static_cast<std::size_t>(chunk.id().x - tile.x * side) * per_chunk;
    const auto top = static_cast<std::size_t>(chunk.id().z - tile.z * side) * per_chunk;
    for (std::size_t z = 0; z <= per_chunk; ++z) {
        for (std::size_t x = 0; x <= per_chunk; ++x) {
            const auto metres = chunk.sample(x * step, z * step);
            heights[(top + z) * OverviewTile::kSamplesPerSide + left + x] =
                static_cast<std::int32_t>(
                    std::lround(metres / OverviewTile::height_unit(tile.level)));
        }
    }
}

}  // namespace

std::uint32_t LandOverviews::version_of(const OverviewTileId& id) const {
    auto version = LandGenerator::kFirstVersion;
    for (const auto& [place, chunk] : store_.changed()) {
        if (covers(id, place)) {
            version += chunk->version() - LandGenerator::kFirstVersion;
        }
    }
    return version;
}

bool LandOverviews::has_ready(const OverviewTileId& id) const {
    const auto found = tiles_.find(id);
    return found != tiles_.end() && found->second.packet.land()->version() == version_of(id);
}

const packets::VWLandOverviewPacket& LandOverviews::get(const OverviewTileId& id) {
    if (!has_ready(id)) {
        tiles_.erase(id);
        drop_longest_unused();
        tiles_.emplace(id, Overview{make(id)});
    }
    auto& overview = tiles_.at(id);
    overview.last_use = ++use_count_;
    return overview.packet;
}

packets::VWLandOverviewPacket LandOverviews::make(const OverviewTileId& id) const {
    const auto untouched = store_.generator().generate(id);
    std::vector<std::int32_t> heights{untouched.heights().begin(), untouched.heights().end()};
    for (const auto& [place, chunk] : store_.changed()) {
        if (covers(id, place)) {
            lay_over(heights, id, *chunk);
        }
    }
    return packets::VWLandOverviewPacket{
        std::make_shared<const OverviewTile>(id, version_of(id), std::move(heights))};
}

void LandOverviews::drop_longest_unused() {
    while (!tiles_.empty() && tiles_.size() >= max_tiles_) {
        tiles_.erase(std::ranges::min_element(
            tiles_, {}, [](const auto& entry) { return entry.second.last_use; }));
    }
}

}  // namespace vw::server
