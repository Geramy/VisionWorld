#include <VWClient/Render/WaterPass.hpp>

namespace vw::client {

WaterPass::WaterPass(const PipelineFactory& factory)
    : pipeline_(factory.make_pipeline(@"water_vertex", @"water_fragment", Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::TestAndWrite)) {}

void WaterPass::encode(id<MTLRenderCommandEncoder> encoder) const {
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:6];
}

}  // namespace vw::client
