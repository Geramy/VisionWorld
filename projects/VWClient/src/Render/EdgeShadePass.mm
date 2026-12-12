#include <VWClient/Render/EdgeShadePass.hpp>

#include <VWClient/Render/ShaderTypes.h>

#include <algorithm>

namespace vw::client {
namespace {

NSString* const kSetting = @"DarkenEdges";
constexpr float kFullAtMetresPerSecond = 3.0F;

}  // namespace

EdgeShadePass::EdgeShadePass(const PipelineFactory& factory)
    : pipeline_(factory.make_pipeline(@"edge_shade_vertex", @"edge_shade_fragment",
                                      Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::TestOnly)) {
    [NSUserDefaults.standardUserDefaults registerDefaults:@{kSetting : @YES}];
}

void EdgeShadePass::encode(id<MTLRenderCommandEncoder> encoder, simd_float3 forward,
                           float metres_per_second) const {
    if (metres_per_second <= 0.0F || ![NSUserDefaults.standardUserDefaults boolForKey:kSetting]) {
        return;
    }
    const VWEdgeShade shade{forward,
                            std::min(metres_per_second / kFullAtMetresPerSecond, 1.0F)};
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setFragmentBytes:&shade length:sizeof(shade) atIndex:VWBufferIndexEdgeShade];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
}

}  // namespace vw::client
