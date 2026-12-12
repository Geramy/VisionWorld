#pragma once

#include <VWClientCore/Land/LandGround.hpp>

#import <Metal/Metal.h>

#include <map>
#include <memory>

namespace vw::client {

/// One chunk in the memory of the graphics chip; see LandMesh.
struct LandPatch {
    id<MTLBuffer> points;
    /// Over the whole patch, skirts included, in metres.
    float lowest;
    float highest;
};

/// Land that is ready to draw and the ground to stand on, made from the same chunks.
/// They always change together.
struct DrawnLand {
    LandGround ground;
    std::map<TerrainChunkId, std::shared_ptr<const LandPatch>> patches;
};

}  // namespace vw::client
