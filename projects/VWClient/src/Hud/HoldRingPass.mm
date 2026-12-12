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

void HoldRingPass::encode_in_room(id<MTLRenderCommandEncoder> encoder, const HoldRing& ring) const {
    if (ring.is_in_room && ring.ray && ring.progress > 0.0F) {
        const auto& [eyes, along] = *ring.ray;
        draw(encoder, {eyes.x(), eyes.y(), eyes.z()},
             simd_normalize(simd_float3{along.x(), along.y(), along.z()}), ring.progress);
    }
}

void HoldRingPass::encode_in_view(id<MTLRenderCommandEncoder> encoder, const HoldRing& ring,
                                  const PlayerHud& hud) {
    const bool is_in_room = ring.is_in_room && ring.ray;
    if (is_in_room || ring.progress <= 0.0F) {
        along_.reset();
        return;
    }
    if (!along_) {
        along_ = ring.ray ? simd_normalize(hud.in_view(ring.ray->direction)) : simd_float3{0, 0, -1};
    }
    draw(encoder, simd_float3{0, 0, 0}, *along_, ring.progress);
}

void HoldRingPass::draw(id<MTLRenderCommandEncoder> encoder, simd_float3 eyes, simd_float3 along,
                        float progress) const {
    const auto right = simd_normalize(simd_cross(along, simd_float3{0, 1, 0}));
    const auto up = simd_cross(right, along);
    const VWHoldRing shape{eyes + along * kAwayMetres, right * kRadiusMetres, up * kRadiusMetres,
                           progress};
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setVertexBytes:&shape length:sizeof(shape) atIndex:VWBufferIndexHoldRing];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
}

}  // namespace vw::client
