#include <metal_stdlib>

#include <VWClient/Render/FarDepth.h>

using namespace metal;

struct LoomBlitFragment {
    float4 position [[position]];
    float2 uv;
    uint view [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

vertex LoomBlitFragment loom_blit_vertex(uint id [[vertex_id]], ushort view [[amplification_id]]) {
    const float2 uv = float2((id << 1) & 2, id & 2);
    const float2 clip = float2(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0);
    return {float4(clip, VW_FAR_DEPTH, 1.0), uv, view, 0, 0};
}

fragment half4 loom_blit_fragment(LoomBlitFragment in [[stage_in]],
                                  texture2d_array<half> frames [[texture(0)]]) {
    constexpr sampler s(mag_filter::linear, min_filter::linear);
    return half4(frames.sample(s, in.uv, in.view).rgb, 1.0h);
}
