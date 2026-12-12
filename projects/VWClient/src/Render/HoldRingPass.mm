#include <VWClient/Render/HoldRingPass.hpp>

#include <VWClient/Render/ShaderTypes.h>

namespace vw::client {
namespace {

constexpr float kAwayMetres = 1.2F;
constexpr float kRadiusMetres = 0.035F;

simd_float3 vector_of(const wire::Vec3& v) {
    return {v.x(), v.y(), v.z()};
}

}  // namespace

HoldRingPass::HoldRingPass(const PipelineFactory& factory)
    : pipeline_(factory.make_pipeline(@"hold_ring_vertex", @"hold_ring_fragment",
                                      Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::TestAndWrite)) {}

void HoldRingPass::encode(id<MTLRenderCommandEncoder> encoder, const HoldRing& ring,
                          const simd_float4x4& room_from_head,
                          const simd_float4x4& world_from_room) const {
    if (ring.progress <= 0.0F) {
        return;
    }
    simd_float3 from = room_from_head.columns[3].xyz;
    simd_float3 along = -room_from_head.columns[2].xyz;
    if (const auto& ray = ring.ray) {
        from = vector_of(ray->origin);
        along = vector_of(ray->direction);
    }
    const auto to_viewer = -simd_normalize(along);
    const auto right = simd_normalize(simd_cross(room_from_head.columns[1].xyz, to_viewer));
    const auto up = simd_cross(to_viewer, right);
    const auto in_world = [&](simd_float3 v, float w) {
        return simd_mul(world_from_room, simd_make_float4(v, w)).xyz;
    };
    const VWHoldRing shape{in_world(from - to_viewer * kAwayMetres, 1),
                           in_world(right * kRadiusMetres, 0), in_world(up * kRadiusMetres, 0),
                           ring.progress};
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setVertexBytes:&shape length:sizeof(shape) atIndex:VWBufferIndexHoldRing];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
}

}  // namespace vw::client
