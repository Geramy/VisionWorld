#include <VWClientCore/Land/LandScene.hpp>

#include <VWShared/Core/WorldPosition.hpp>

namespace vw::client {
namespace {

PieceShape flat(const wire::Vec3& corner, double metres) {
    return PieceShape::flat({corner.x(), corner.y(), corner.z()}, metres);
}

}  // namespace

PieceShape LandScene::shape_of(const TerrainChunkId& chunk) const {
    return flat(offset_between(origin_, chunk.corner()), double{TerrainChunkId::kSizeMetres});
}

PieceShape LandScene::shape_of(const OverviewTileId& tile) const {
    return flat(offset_between(origin_, tile.corner()),
                static_cast<double>(tile.sectors_per_side()) * kSectorSizeMetres);
}

}  // namespace vw::client
