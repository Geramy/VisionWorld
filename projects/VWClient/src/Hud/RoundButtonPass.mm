#include <VWClient/Hud/RoundButtonPass.hpp>

namespace vw::client {

RoundButtonPass::RoundButtonPass(const PipelineFactory& factory)
    : pipeline_(factory.make_pipeline(@"round_button_vertex", @"round_button_fragment",
                                      Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::TestAndWrite)) {}

void RoundButtonPass::encode(id<MTLRenderCommandEncoder> encoder,
                             const VWRoundButton& button) const {
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setVertexBytes:&button length:sizeof(button) atIndex:VWBufferIndexRoundButton];
    [encoder setFragmentBytes:&button length:sizeof(button) atIndex:VWBufferIndexRoundButton];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
}

}  // namespace vw::client
