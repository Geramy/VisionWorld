#pragma once

#include <VWClientCore/Land/PieceShape.hpp>
#include <VWClientCore/World/Scene.hpp>
#include <VWShared/Terrain/OverviewTileId.hpp>
#include <VWShared/Terrain/TerrainChunkId.hpp>

namespace vw::client {

/// Where land lies in the scene around the player, which begins at some place in the world.
class LandScene {
public:
    explicit LandScene(const Scene& scene) : scene_(scene) {}

    [[nodiscard]] PieceShape shape_of(const TerrainChunkId& chunk) const;
    [[nodiscard]] PieceShape shape_of(const OverviewTileId& tile) const;

    [[nodiscard]] const Scene& scene() const { return scene_; }

private:
    Scene scene_;
};

}  // namespace vw::client
