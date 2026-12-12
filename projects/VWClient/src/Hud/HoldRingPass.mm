#include <VWClient/Hud/HoldRingPass.hpp>

#include <VWClient/Render/ShaderTypes.h>

namespace vw::client {
namespace {

constexpr float kAwayMetres = 1.2F;
constexpr float kRadiusMetres = 0.035F;

}  // namespace

HoldRingPass::HoldRingPass(const PipelineFactory& factory)
    : pipeline_(factory.make_pipeline(@"hold_ring_vertex", @"hold_ring_fragment",
                                      Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::CoverAll)) {}

void HoldRingPass::encode(id<MTLRenderCommandEncoder> encoder, const HoldRing& ring,
                          const PlayerHud& hud) {
    if (ring.progress <= 0.0F) {
        along_.reset();
        return;
    }
    if (!along_) {
        along_ = ring.ray ? simd_normalize(hud.in_view(ring.ray->direction)) : simd_float3{0, 0, -1};
    }
    const auto right = simd_normalize(simd_cross(*along_, simd_float3{0, 1, 0}));
    const auto up = simd_cross(right, *along_);
    const VWHoldRing shape{*along_ * kAwayMetres, right * kRadiusMetres, up * kRadiusMetres,
                           ring.progress};
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setVertexBytes:&shape length:sizeof(shape) atIndex:VWBufferIndexHoldRing];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
}

}  // namespace vw::client
