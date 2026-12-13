#pragma once

#include <VWClient/Land/DrawnLand.hpp>
#include <VWClient/Land/FarLand.hpp>
#include <VWClient/Render/ShaderTypes.h>
#include <VWClientCore/Land/FarChoice.hpp>
#include <VWClientCore/Land/FarSeams.hpp>
#include <VWClientCore/Land/LandScene.hpp>
#include <VWClientCore/Land/PieceShape.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <vector>

namespace vw::client {

/// Which blocks of far land are drawn, and how finely, wherever the player looks. It is kept from picture to
/// picture, and a picture looks only at what may have to change.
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
    /// What is drawn of a tile.
    struct Tile {
        VWFarTile shown;
        std::shared_ptr<const FarPatch> patch;
        Box box;
        /// Empty until they were worked out for this scene. The box of the tile has to do until then.
        std::vector<Box> boxes;
        std::vector<FarSeams::Skirt> skirts;
        bool is_in_sight = false;

        [[nodiscard]] bool is_drawn(std::size_t block) const { return FarSeams::is_drawn(shown.cells[FarSeams::place_of(block)]); }

    private:
        friend FarLandChoice;

        PieceShape shape;
        FarChoice choice;
        /// When the player has walked as far as that, they may see it or no longer see it.
        double due = 0.0;
        /// A bit for each block in whose place there is finer land.
        std::uint64_t covered = 0;
        bool has_changed = true;
        bool has_other_seams = true;
    };
    using Tiles = std::map<globe::PieceId, Tile>;

    /// For `nearness` see LandSight.
    const Tiles& tiles_for(const Land& land, simd_float3 eye, float nearness);

private:
    /// Where finer land lies in a tile of the next coarser kind.
    struct Parent {
        globe::PieceId id;
        std::uint64_t bit;
    };
    [[nodiscard]] static Parent parent_of(const globe::PieceId& finer);

    void walk_to(const Scene& scene, simd_float3 eye);
    void take(const Land& land);
    void look_for_tiles(simd_float3 eye);
    void cover(const Land& land);
    /// Tells tiles that have changed to their neighbours.
    void join();
    /// The next tile on that side, if it is in sight.
    [[nodiscard]] Tile* beside(const globe::PieceId& id, FarSeams::Side side);

    std::uint64_t land_number_ = 0;
    std::optional<Scene> scene_;
    simd_float3 eye_{};
    double walked_ = 0.0;
    float nearness_ = 0.0F;
    /// Whether another tile is in sight than before, or other finer land is there.
    bool is_other_land_ = false;
    Tiles tiles_;
};

}  // namespace vw::client
