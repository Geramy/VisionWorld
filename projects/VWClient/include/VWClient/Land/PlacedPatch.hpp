#pragma once

#include <VWClient/Land/DrawnLand.hpp>
#include <VWClient/Render/PlacedPiece.hpp>
#include <VWClient/Render/ViewBounds.hpp>
#include <VWClientCore/Land/LandScene.hpp>
#include <VWClientCore/Land/PieceShape.hpp>

#include <vector>

namespace vw::client {

/// A patch of land and where it lies in the scene. Working that out takes longer than drawing
/// with it, so it is kept until other land comes or the scene moves.
struct PlacedPatch {
    [[nodiscard]] static std::vector<PlacedPatch> all_of(const DrawnLand& land, const LandScene& scene);

    [[nodiscard]] bool is_in_view(const ViewBounds& bounds) const { return bounds.may_see(low, high); }

    globe::PieceId id;
    PieceShape shape;
    VWLandPiece piece;
    /// Around all of it.
    simd_float3 low;
    simd_float3 high;
    /// Stays valid as long as the land.
    const LandPatch* patch;
};

}  // namespace vw::client
