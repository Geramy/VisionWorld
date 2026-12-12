#include <metal_stdlib>

#include <VWClient/Render/ShaderTypes.h>

using namespace metal;

/// Cosines of the angle from where the head faces: clear within 22 degrees, and
/// darkest from 48 degrees outwards.
constant float kClear = 0.927;
constant float kDarkest = 0.669;
constant float kMostShade = 0.72;

struct EdgeShadeFragment {
    float4 position [[position]];
    float2 clip;
    uint view [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

vertex EdgeShadeFragment edge_shade_vertex(uint id [[vertex_id]], ushort view [[amplification_id]]) {
    const float2 clip = float2((id << 1) & 2, id & 2) * 2.0 - 1.0;
    // Depth 1 is in front of everything.
    return {float4(clip, 1.0, 1.0), clip, view, 0, 0};
}

/// Measured as an angle from the head, so both eyes see the edge in one place.
fragment float4 edge_shade_fragment(EdgeShadeFragment in [[stage_in]],
                                    constant VWEdgeShade& shade [[buffer(VWBufferIndexEdgeShade)]],
                                    constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    constant auto& view = scene.views[in.view];
    const float4 world = view.world_from_clip * float4(in.clip, 0.5, 1.0);
    const float3 direction = normalize(world.xyz / world.w - view.eye_position);
    const float outwards = smoothstep(kClear, kDarkest, dot(direction, shade.forward));
    return float4(0.0, 0.0, 0.0, outwards * kMostShade * shade.strength);
}
