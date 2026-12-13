#pragma once

#include <VWClient/Land/DrawnLand.hpp>
#include <VWClient/Land/FarLand.hpp>
#include <VWClient/Render/ShaderTypes.h>
#include <VWClientCore/Land/LandScene.hpp>
#include <VWClientCore/Land/PieceShape.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::client {

/// Which blocks of far land are drawn, and how finely, wherever the player looks. It hardly
/// changes from one picture to the next and takes long to find out, so it is kept.
class FarLandChoice {
public:
    struct Land {
        const FarLand& far;
        const DrawnLand& near;
        LandScene places;
        /// Another one whenever one of these changes; see WorldGround.
        std::uint64_t number;
    };
    /// What encloses a part of the land.
    struct Box {
        simd_float3 low;
        simd_float3 high;
    };
    struct Block {
        /// Its place in the tile, and how wide its cells are; see FarMesh.
        std::size_t place;
        std::size_t cell;
        Box box;
    };
    struct Tile {
        VWLandPiece piece;
        /// Stays valid as long as the land.
        const FarPatch* patch;
        Box box;
        std::vector<Block> blocks;
    };

    /// Chooses anew after other land has come or `eye` has moved some metres. For `nearness` see
    /// LandSight.
    const std::vector<Tile>& tiles_for(const Land& land, simd_float3 eye, float nearness);

private:
    [[nodiscard]] static Tile tile_for(const globe::PieceId& id, const FarPatch& patch, const PieceShape& shape,
                                       const Land& land, simd_float3 eye, float nearness);

    std::uint64_t land_number_ = 0;
    simd_float3 eye_{};
    float nearness_ = 0.0F;
    std::vector<Tile> tiles_;
};

}  // namespace vw::client
