#pragma once

#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/FrameMemory.hpp>
#include <VWClient/Render/ViewBounds.hpp>
#include <VWClient/Things/ThingShaderTypes.h>
#include <VWClient/Things/ThrownShadows.hpp>
#include <VWClientCore/Things/ThingScene.hpp>

#import <Metal/Metal.h>

#include <cstddef>
#include <vector>

namespace vw::client {

/// Draws what the things around the player keep from the sun, on the ground below them. The
/// ground under one shadow counts as even, so what is very wide has none.
class ThingShadows {
public:
    explicit ThingShadows(const PipelineFactory& factory);

    struct Sight {
        /// The way to it.
        simd_float3 sun;
        simd_float3 eye;
        const ViewBounds& bounds;
        bool is_wanted = true;
    };

    /// After `list` has looked, with the things that `things` put there. Those out of view count
    /// too, as their shadows may be in view.
    void prepare(const SceneList& list, const ThingScene& things, const WorldGround& ground,
                 const Sight& sight, FrameMemory& memory);
    /// After the land and before all that stands on it.
    void encode(id<MTLRenderCommandEncoder> encoder) const;

private:
    void add(const NearThing& thing, const ThingScene& things, const WorldGround& ground,
             const Sight& sight);

    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    ThrownShadows thrown_;
    std::vector<VWThingShadow> shadows_;
    FrameMemory::Place drawn_;
};

}  // namespace vw::client
