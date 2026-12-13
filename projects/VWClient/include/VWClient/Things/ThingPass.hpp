#pragma once

#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/SceneUniformRing.hpp>
#include <VWClient/Things/PlacedThings.hpp>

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
    void encode(id<MTLRenderCommandEncoder> encoder) const;

private:
    id<MTLDevice> device_;
    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    ThingMeshes meshes_;
    PlacedThings placed_;
    /// One for each frame in flight. They grow with what is built.
    std::array<id<MTLBuffer>, SceneUniformRing::kFramesInFlight> buffers_{};
    std::size_t slot_ = 0;
    std::size_t count_ = 0;
};

}  // namespace vw::client
