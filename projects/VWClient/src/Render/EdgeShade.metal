#include <metal_stdlib>

#include <VWClient/Render/ShaderTypes.h>

using namespace metal;

struct EdgeShadeFragment {
    float4 position [[position]];
    float3 direction;
    uint view [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

vertex EdgeShadeFragment edge_shade_vertex(uint id [[vertex_id]], ushort view [[amplification_id]],
                                           constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    const float2 clip = float2((id << 1) & 2, id & 2) * 2.0 - 1.0;
    constant auto& eye = scene.views[view];
    const float4 world = eye.world_from_clip * float4(clip, 0.5, 1.0);
    // Depth 1 is in front of everything.
    return {float4(clip, 1.0, 1.0), world.xyz / world.w - eye.eye_position, view, 0, 0};
}

/// Measured as an angle from the head, so both eyes see the edge in one place.
fragment float4 edge_shade_fragment(EdgeShadeFragment in [[stage_in]],
                                    constant VWEdgeShade& shade [[buffer(VWBufferIndexEdgeShade)]]) {
    const float3 direction = normalize(in.direction);
    const float outwards = smoothstep(shade.clear, shade.darkest, dot(direction, shade.forward));
    return float4(0.0, 0.0, 0.0, mix(outwards * shade.strength, 1.0, shade.darkness));
}
