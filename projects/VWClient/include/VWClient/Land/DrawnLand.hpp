#pragma once

#include <VWClientCore/Land/LandSnapshot.hpp>

#import <Metal/Metal.h>

#include <cstddef>
#include <map>
#include <memory>

namespace vw::client {

/// One chunk in the memory of the graphics chip; see LandMesh.
struct LandPatch {
    id<MTLBuffer> points;
    /// Over the whole patch, skirts included, in metres.
    float lowest;
    float highest;
    /// The surface of rivers and lakes; see WaterMesh. Null when there is none.
    id<MTLBuffer> water;
    std::size_t water_points;
    /// See BareRock.
    bool has_rock = true;
};

/// Land that is ready to draw and the ground to stand on, made from the same chunks.
/// They always change together.
struct DrawnLand {
    LandSnapshot land;
    std::map<globe::PieceId, std::shared_ptr<const LandPatch>> patches;
};

}  // namespace vw::client
