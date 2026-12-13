#include <VWServer/Land/ChangedLand.hpp>

namespace vw::server {

void ChangedLand::put(const std::shared_ptr<const TerrainChunk>& chunk) {
    const auto& id = chunk->id();
    for (const auto level : {OverviewTileId::kNear, OverviewTileId::kFar}) {
        // A tile has 2 to the power of its level chunks along each side.
        auto& under = tiles_[{.level = level, .x = id.x >> level, .z = id.z >> level}];
        under.chunks.insert_or_assign(id, chunk);
        ++under.change_count;
    }
}

const ChangedLand::Under& ChangedLand::under(const OverviewTileId& tile) const {
    static const Under kNothing;
    const auto found = tiles_.find(tile);
    return found == tiles_.end() ? kNothing : found->second;
}

}  // namespace vw::server
