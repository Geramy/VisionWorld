#include <VWClientCore/Land/WaterMesh.hpp>

#include <algorithm>
#include <limits>

namespace vw::client {

WaterMesh::WaterMesh(const TerrainChunk& chunk) {
    if (!chunk.water()) {
        return;
    }
    const Scale scale{static_cast<float>(TerrainChunk::kWaterStepMetres * chunk.id().cell_metres()), 0.01F,
                      TerrainChunk::kWaterStepMetres};
    for (std::size_t z = 0; z + 1 < TerrainChunk::kWaterSamplesPerSide; ++z) {
        for (std::size_t x = 0; x + 1 < TerrainChunk::kWaterSamplesPerSide; ++x) {
            add_cell(chunk, scale, x, z);
        }
    }
}

WaterMesh::WaterMesh(const OverviewTile& tile) {
    if (!tile.water()) {
        return;
    }
    constexpr auto kPerBlock = FarMesh::kCellsPerBlock / TerrainChunk::kWaterStepMetres;
    const Scale scale{static_cast<float>(TerrainChunk::kWaterStepMetres * tile.id().cell_metres()),
                      OverviewTile::height_unit(tile.id().level), TerrainChunk::kWaterStepMetres};
    for (std::size_t block = 0; block < FarMesh::kBlocks; ++block) {
        const auto left = block % FarMesh::kBlocksPerSide * kPerBlock;
        const auto top = block / FarMesh::kBlocksPerSide * kPerBlock;
        for (auto z = top; z < top + kPerBlock; ++z) {
            for (auto x = left; x < left + kPerBlock; ++x) {
                add_cell(tile, scale, x, z);
            }
        }
        starts_[block + 1] = static_cast<std::uint32_t>(points_.size());
    }
}

template <typename Land>
void WaterMesh::add_cell(const Land& land, const Scale& scale, std::size_t x, std::size_t z) {
    if (!land.water()->covers(x, z)) {
        return;
    }
    const auto level = [&](std::size_t east, std::size_t south) {
        return static_cast<float>(land.water()->sample(x + east, z + south)) * scale.metres_per_unit;
    };
    const auto highest = std::max({level(0, 0), level(1, 0), level(0, 1), level(1, 1)});
    auto ground = std::numeric_limits<float>::max();
    for (auto row = z * scale.land_cells; row <= (z + 1) * scale.land_cells; ++row) {
        for (auto column = x * scale.land_cells; column <= (x + 1) * scale.land_cells; ++column) {
            ground = std::min(ground, land.sample(column, row));
        }
    }
    if (highest <= ground || highest <= kSeaLevelMetres) {
        return;
    }
    // Cut like TerrainChunk::height_between().
    constexpr std::array<std::array<std::size_t, 2>, 6> kCorners{
        {{0, 0}, {0, 1}, {1, 0}, {1, 0}, {0, 1}, {1, 1}}};
    for (const auto& [east, south] : kCorners) {
        points_.push_back({static_cast<float>(x + east) * scale.metres, level(east, south),
                           static_cast<float>(z + south) * scale.metres});
    }
}

}  // namespace vw::client
