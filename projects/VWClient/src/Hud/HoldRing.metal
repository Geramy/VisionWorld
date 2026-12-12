#include <metal_stdlib>

using namespace metal;

#include <VWClient/Hud/FlatSpace.h>
#include <VWClient/Render/ShaderTypes.h>

struct HoldRingFragment {
    float4 position [[position]];
    float2 corner;
    float progress [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

vertex HoldRingFragment hold_ring_vertex(uint id [[vertex_id]], ushort view [[amplification_id]],
                                         constant VWHoldRing& ring [[buffer(VWBufferIndexHoldRing)]],
                                         constant VWFlatSpace& space [[buffer(VWBufferIndexFlatSpace)]]) {
    const float2 corner = float2(id & 1, id >> 1) * 2.0 - 1.0;
    const float3 at = ring.centre + ring.right * corner.x + ring.up * corner.y;
    return {on_screen(at, view, space), corner, ring.progress, 0,
            0};
}

/// A dark track, which a white arc fills clockwise from the top.
fragment float4 hold_ring_fragment(HoldRingFragment in [[stage_in]]) {
    constexpr float kMiddle = 0.8;
    constexpr float kHalfTrack = 0.18;
    constexpr float kHalfArc = 0.12;
    const float away = abs(length(in.corner) - kMiddle);
    const float pixel = fwidth(length(in.corner));
    const float track = smoothstep(kHalfTrack + pixel, kHalfTrack - pixel, away);
    const float turn = fract(atan2(in.corner.x, in.corner.y) / (2.0 * M_PI_F));
    const float arc = turn <= in.progress ? smoothstep(kHalfArc + pixel, kHalfArc - pixel, away) : 0.0;
    const float alpha = track * mix(0.5, 1.0, arc);
    // Nothing there must not hide what is behind.
    if (alpha < 0.01) {
        discard_fragment();
    }
    return float4(float3(arc), alpha);
}
