#include <VWClient/Render/EdgeShadePass.hpp>

#include <VWClient/Comfort/ComfortSettings.hpp>
#include <VWClient/Render/ShaderTypes.h>

#include <algorithm>

namespace vw::client {
namespace {

constexpr float kFullAtMetresPerSecond = Pace::kNormalWalk;
/// 22 and 48 degrees, and 14 and 34.
constexpr VWEdgeShade kNormal{{}, 0.72F, 0.927F, 0.669F};
constexpr VWEdgeShade kStrong{{}, 0.9F, 0.970F, 0.829F};

}  // namespace

EdgeShadePass::EdgeShadePass(const PipelineFactory& factory)
    : pipeline_(factory.make_pipeline(@"edge_shade_vertex", @"edge_shade_fragment",
                                      Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::TestOnly)) {}

void EdgeShadePass::encode(id<MTLRenderCommandEncoder> encoder, simd_float3 forward,
                           float metres_per_second) const {
    const auto setting = ComfortSettings::dark_edges();
    if (metres_per_second <= 0.0F || setting == DarkEdges::Off) {
        return;
    }
    auto shade = setting == DarkEdges::Strong ? kStrong : kNormal;
    shade.forward = forward;
    shade.strength *= std::min(metres_per_second / kFullAtMetresPerSecond, 1.0F);
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setFragmentBytes:&shade length:sizeof(shade) atIndex:VWBufferIndexEdgeShade];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
}

}  // namespace vw::client
