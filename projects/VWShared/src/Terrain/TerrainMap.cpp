#include <VWShared/Terrain/TerrainMap.hpp>

#include <VWShared/Terrain/LandSpot.hpp>


#include <algorithm>
#include <utility>

namespace vw {

void TerrainMap::put(std::shared_ptr<const TerrainChunk> chunk) {
    const auto id = chunk->id();
    chunks_.insert_or_assign(id, std::move(chunk));
}

std::shared_ptr<const TerrainChunk> TerrainMap::find(const globe::PieceId& id) const {
    const auto found = chunks_.find(id);
    return found == chunks_.end() ? nullptr : found->second;
}

std::optional<float> TerrainMap::height_at(const wire::WorldPosition& position) const {
    const auto spot = LandSpot::at(position);
    const auto found = chunks_.find(spot.piece);
    if (found == chunks_.end()) {
        return std::nullopt;
    }
    return found->second->height_at(spot.column, spot.row);
}

float TerrainMap::water_at(const wire::WorldPosition& position) const {
    const auto spot = LandSpot::at(position);
    const auto found = chunks_.find(spot.piece);
    if (found == chunks_.end()) {
        return kSeaLevelMetres;
    }
    return std::max(found->second->water_at(spot.column, spot.row).value_or(kSeaLevelMetres),
                    kSeaLevelMetres);
}

}  // namespace vw
