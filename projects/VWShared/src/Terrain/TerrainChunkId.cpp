#include <VWShared/Terrain/TerrainChunkId.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <limits>

namespace vw {
namespace {

constexpr auto kChunksPerSector =
    static_cast<std::int64_t>(kSectorSizeMetres) / TerrainChunkId::kSizeMetres;

std::int64_t chunk_along_axis(std::int32_t sector, float local) {
    return sector * kChunksPerSector +
           static_cast<std::int64_t>(local) / TerrainChunkId::kSizeMetres;
}

/// Rounds down, also below zero.
std::int64_t sector_of(std::int64_t chunk) {
    return (chunk - (chunk < 0 ? kChunksPerSector - 1 : 0)) / kChunksPerSector;
}

float local_of(std::int64_t chunk) {
    return static_cast<float>((chunk - sector_of(chunk) * kChunksPerSector) *
                              TerrainChunkId::kSizeMetres);
}

bool is_on_the_map(std::int64_t chunk) {
    using Sector = std::numeric_limits<std::int32_t>;
    return chunk >= Sector::min() * kChunksPerSector &&
           chunk < (Sector::max() + std::int64_t{1}) * kChunksPerSector;
}

}  // namespace

TerrainChunkId TerrainChunkId::containing(const wire::WorldPosition& position) {
    return {.x = chunk_along_axis(position.sector_x(), position.local().x()),
            .z = chunk_along_axis(position.sector_z(), position.local().z())};
}

wire::WorldPosition TerrainChunkId::corner() const {
    return {static_cast<std::int32_t>(sector_of(x)), static_cast<std::int32_t>(sector_of(z)),
            wire::Vec3{local_of(x), 0.0F, local_of(z)}};
}

bool TerrainChunkId::is_valid() const {
    return is_on_the_map(x) && is_on_the_map(z);
}

}  // namespace vw
