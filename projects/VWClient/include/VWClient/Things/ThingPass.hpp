#pragma once

#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/SceneUniformRing.hpp>
#include <VWClient/Things/PlacedThings.hpp>
#include <VWClient/Things/ThingShadows.hpp>

#import <Metal/Metal.h>

#include <array>
#include <cstddef>

namespace vw::client {

/// Draws what people built. All things with the same shape are drawn at once.
class ThingPass {
public:
    ThingPass(const PipelineFactory& factory, id<MTLDevice> device);

    /// `slot` is that of SceneUniformRing.
    void prepare(const ThingsMoment& things, const wire::WorldPosition& origin, simd_float3 eye,
                 const ViewBounds& bounds, std::size_t slot);
    /// What they keep from the sun, for things that were prepared before.
    void prepare_shadows(const WorldGround& ground, const ThingShadows::Sight& sight) {
        shadows_.prepare(placed_, ground, sight, slot_);
    }
    /// After the land and before all that stands on it.
    void encode_shadows(id<MTLRenderCommandEncoder> encoder) const { shadows_.encode(encoder); }
    void encode(id<MTLRenderCommandEncoder> encoder) const;

private:
    id<MTLDevice> device_;
    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    ThingMeshes meshes_;
    PlacedThings placed_;
    ThingShadows shadows_;
    /// One for each frame in flight. They grow with what is built.
    std::array<id<MTLBuffer>, SceneUniformRing::kFramesInFlight> buffers_{};
    std::size_t slot_ = 0;
    std::size_t count_ = 0;
};

}  // namespace vw::client
