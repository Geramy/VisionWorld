#include <VWClient/Render/EdgeShadePass.hpp>

#include <VWClient/Comfort/ComfortSettings.hpp>
#include <VWClient/Render/ShaderTypes.h>

namespace vw::client {
namespace {

/// 34 and 54 degrees, and 22 and 48.
constexpr VWEdgeShade kNormal{{}, 0.45F, 0.829F, 0.588F, 0.0F};
constexpr VWEdgeShade kStrong{{}, 0.72F, 0.927F, 0.669F, 0.0F};

}  // namespace

EdgeShadePass::EdgeShadePass(const PipelineFactory& factory)
    : pipeline_(factory.make_pipeline(@"edge_shade_vertex", @"edge_shade_fragment",
                                      Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::TestOnly)) {}

void EdgeShadePass::encode(id<MTLRenderCommandEncoder> encoder, simd_float3 forward,
                           float darkened, float darkness) const {
    const auto setting = ComfortSettings::dark_edges();
    if (setting == DarkEdges::Off) {
        darkened = 0.0F;
    }
    if (darkened <= 0.0F && darkness <= 0.0F) {
        return;
    }
    auto shade = setting == DarkEdges::Strong ? kStrong : kNormal;
    shade.forward = forward;
    shade.strength *= darkened;
    shade.darkness = darkness;
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setVertexBytes:&shade length:sizeof(shade) atIndex:VWBufferIndexEdgeShade];
    // The clear middle is left out, as even a fully clear pixel costs time.
    const NSUInteger first = darkness > 0.0F ? 0 : VWEdgeShadeRingCorners;
    [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:first vertexCount:VWEdgeShadeCorners - first];
}

}  // namespace vw::client
