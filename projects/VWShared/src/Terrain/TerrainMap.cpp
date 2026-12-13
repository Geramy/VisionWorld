#include <VWShared/Terrain/TerrainMap.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <utility>

namespace vw {

void TerrainMap::put(std::shared_ptr<const TerrainChunk> chunk) {
    const auto id = chunk->id();
    chunks_.insert_or_assign(id, std::move(chunk));
}

std::shared_ptr<const TerrainChunk> TerrainMap::find(const TerrainChunkId& id) const {
    const auto found = chunks_.find(id);
    return found == chunks_.end() ? nullptr : found->second;
}

std::optional<float> TerrainMap::height_at(const wire::WorldPosition& position) const {
    const auto found = chunks_.find(TerrainChunkId::containing(position));
    if (found == chunks_.end()) {
        return std::nullopt;
    }
    const auto inside = offset_between(found->first.corner(), position);
    return found->second->height_at(inside.x(), inside.z());
}

float TerrainMap::water_at(const wire::WorldPosition& position) const {
    const auto found = chunks_.find(TerrainChunkId::containing(position));
    if (found == chunks_.end()) {
        return kSeaLevelMetres;
    }
    const auto inside = offset_between(found->first.corner(), position);
    return std::max(found->second->water_at(inside.x(), inside.z()).value_or(kSeaLevelMetres),
                    kSeaLevelMetres);
}

}  // namespace vw
