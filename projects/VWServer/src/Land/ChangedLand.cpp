#include <VWServer/Land/ChangedLand.hpp>

namespace vw::server {

void ChangedLand::put(const std::shared_ptr<const TerrainChunk>& chunk) {
    const auto& id = chunk->id();
    for (const auto level : {OverviewTile::kNear, OverviewTile::kFar}) {
        auto& under = tiles_[id.within(level)];
        under.chunks.insert_or_assign(id, chunk);
        ++under.change_count;
    }
}

const ChangedLand::Under& ChangedLand::under(const globe::PieceId& tile) const {
    static const Under kNothing;
    const auto found = tiles_.find(tile);
    return found == tiles_.end() ? kNothing : found->second;
}

}  // namespace vw::server
