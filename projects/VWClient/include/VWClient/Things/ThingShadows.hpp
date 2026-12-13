#pragma once

#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/FrameMemory.hpp>
#include <VWClient/Things/ThingShaderTypes.h>
#include <VWClient/Things/ThrownShadows.hpp>
#include <VWClientCore/Things/ThingScene.hpp>

#import <Metal/Metal.h>

#include <cstddef>
#include <span>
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
        bool is_wanted = true;
    };

    /// After `list` has looked, with the things that `things` put there. Those out of view count
    /// too, as their shadows may be in view.
    void prepare(const SceneList& list, const ThingScene& things, const WorldGround& ground,
                 const Sight& sight, FrameMemory& memory);
    /// After the land and before all that stands on it.
    void encode(id<MTLRenderCommandEncoder> encoder) const;

private:
    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    ThrownShadows thrown_;
    /// Of the blocks that may throw one into view.
    std::vector<std::span<const VWThingShadow>> near_;
    std::size_t count_ = 0;
    FrameMemory::Place drawn_;
};

}  // namespace vw::client
