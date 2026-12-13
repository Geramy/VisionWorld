#pragma once

#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/SceneUniformRing.hpp>
#include <VWClient/Render/ViewBounds.hpp>
#include <VWClient/Things/ThingShaderTypes.h>
#include <VWClient/Things/ThrownShadows.hpp>
#include <VWClientCore/Things/ThingScene.hpp>

#import <Metal/Metal.h>

#include <array>
#include <cstddef>
#include <vector>

namespace vw::client {

/// Draws what the things around the player keep from the sun, on the ground below them. The
/// ground under one shadow counts as even, so what is very wide has none.
class ThingShadows {
public:
    ThingShadows(const PipelineFactory& factory, id<MTLDevice> device);

    struct Sight {
        /// The way to it.
        simd_float3 sun;
        simd_float3 eye;
        const ViewBounds& bounds;
    };

    /// After `list` has looked, with the things that `things` put there. Those out of view count
    /// too, as their shadows may be in view. `slot` is that of SceneUniformRing.
    void prepare(const SceneList& list, const ThingScene& things, const WorldGround& ground,
                 const Sight& sight, std::size_t slot);
    /// After the land and before all that stands on it.
    void encode(id<MTLRenderCommandEncoder> encoder) const;

private:
    void add(const NearThing& thing, things::Shape shape, const WorldGround& ground, const Sight& sight);

    id<MTLDevice> device_;
    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    ThrownShadows thrown_;
    std::vector<VWThingShadow> shadows_;
    std::array<id<MTLBuffer>, SceneUniformRing::kFramesInFlight> buffers_{};
    std::size_t slot_ = 0;
};

}  // namespace vw::client
