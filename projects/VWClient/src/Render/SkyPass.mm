#include <VWClient/Render/SkyPass.hpp>

namespace vw::client {

SkyPass::SkyPass(const PipelineFactory& factory)
    : pipelines_{factory.make_paintable(@"sky_vertex", @"sky_plain_fragment", Blending::Opaque),
                 factory.make_paintable(@"sky_vertex", @"sky_fragment", Blending::Opaque)},
      depth_(factory.make_depth_state(DepthUse::TestAndWrite)) {}

void SkyPass::encode(id<MTLRenderCommandEncoder> encoder, GraphicsStep step, bool is_painted) const {
    [encoder setRenderPipelineState:pipelines_[static_cast<std::size_t>(step)].get(is_painted)];
    [encoder setDepthStencilState:depth_];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
}

}  // namespace vw::client
