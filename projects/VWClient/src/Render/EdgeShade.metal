#include <metal_stdlib>

#include <VWClient/Render/ShaderTypes.h>

using namespace metal;

struct EdgeShadeFragment {
    float4 position [[position]];
    half dark;
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

/// Wider than any eye sees.
constant float kBehindCosine = -0.2;

/// Rings around where the head faces, so both eyes see the edge in one place: a disc that only a
/// darkness of the whole view needs, some in which it gets darker, and all the rest. They lie infinitely far away.
vertex EdgeShadeFragment edge_shade_vertex(uint id [[vertex_id]], ushort view [[amplification_id]],
                                           constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]],
                                           constant VWEdgeShade& shade [[buffer(VWBufferIndexEdgeShade)]]) {
    constexpr uchar2 corners[] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
    const uint quad = id / 6;
    const uint edge = quad / VWEdgeShadeSides + corners[id % 6].x;
    const uint side = quad % VWEdgeShadeSides + corners[id % 6].y;

    const float out = saturate((float(edge) - 1.0) / VWEdgeShadeSteps);
    const float cosine = edge == 0                     ? 1.0
                         : edge > VWEdgeShadeSteps + 1 ? kBehindCosine
                                                       : mix(shade.clear, shade.darkest, out);
    const float3 right = normalize(cross(shade.forward, abs(shade.forward.y) < 0.9 ? float3(0, 1, 0) : float3(1, 0, 0)));
    const float3 up = cross(right, shade.forward);
    float cos_around;
    const float sin_around = sincos(float(side % VWEdgeShadeSides) * 2.0 * M_PI_F / VWEdgeShadeSides, cos_around);
    const float3 direction = cosine * shade.forward + sqrt(1.0 - cosine * cosine) * (cos_around * right + sin_around * up);

    const float4 clip = scene.views[view].projection_from_world * float4(direction, 0.0);
    // Depth 1 is in front of everything.
    return {float4(clip.xy, clip.w, clip.w),
            half(mix(smoothstep(0.0, 1.0, out) * shade.strength, 1.0, shade.darkness)), 0, 0};
}

fragment half4 edge_shade_fragment(EdgeShadeFragment in [[stage_in]]) {
    return half4(0.0h, 0.0h, 0.0h, in.dark);
}
