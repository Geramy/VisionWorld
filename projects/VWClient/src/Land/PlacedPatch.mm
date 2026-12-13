#include <VWClient/Land/PlacedPatch.hpp>

#include <VWShared/Terrain/TerrainChunk.hpp>

namespace vw::client {

std::vector<PlacedPatch> PlacedPatch::all_of(const DrawnLand& land, const LandScene& scene) {
    std::vector<PlacedPatch> placed;
    placed.reserve(land.patches.size());
    for (const auto& [id, patch] : land.patches) {
        const auto shape = scene.shape_of(id);
        const auto [low, high] = shape.box(patch->lowest, patch->highest);
        placed.push_back({.id = id,
                          .shape = shape,
                          .piece = PlacedPiece::of(shape, static_cast<float>(id.cell_metres()), kSeaLevelMetres),
                          .low = PlacedPiece::vector_of(low),
                          .high = PlacedPiece::vector_of(high),
                          .patch = patch.get()});
    }
    return placed;
}

}  // namespace vw::client
