#include <VWClient/Render/SkyPass.hpp>

namespace vw::client {

SkyPass::SkyPass(const PipelineFactory& factory)
    : pipeline_(factory.make_paintable(@"sky_vertex", @"sky_fragment", Blending::Opaque)),
      depth_(factory.make_depth_state(DepthUse::TestAndWrite)) {}

void SkyPass::encode(id<MTLRenderCommandEncoder> encoder, bool is_painted) const {
    [encoder setRenderPipelineState:pipeline_.get(is_painted)];
    [encoder setDepthStencilState:depth_];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
}

}  // namespace vw::client
