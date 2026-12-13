#pragma once

#include <VWClientCore/Land/PieceShape.hpp>
#include <VWShared/Terrain/OverviewTileId.hpp>
#include <VWShared/Terrain/TerrainChunkId.hpp>

namespace vw::client {

/// Where land lies in the scene around the player, which begins at some place in the world.
class LandScene {
public:
    explicit LandScene(const wire::WorldPosition& origin) : origin_(origin) {}

    [[nodiscard]] PieceShape shape_of(const TerrainChunkId& chunk) const;
    [[nodiscard]] PieceShape shape_of(const OverviewTileId& tile) const;

    [[nodiscard]] const wire::WorldPosition& origin() const { return origin_; }

private:
    wire::WorldPosition origin_;
};

}  // namespace vw::client
