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

struct LoomBlitParams {
    uint width;
    uint height;
    uint eye_stride;
    uint pad;
};

fragment half4 loom_blit_fragment(LoomBlitFragment in [[stage_in]],
                                  device const uint* pixels [[buffer(0)]],
                                  constant LoomBlitParams& p [[buffer(1)]]) {
    const uint x = min(uint(in.uv.x * float(p.width)), p.width - 1U);
    const uint y = min(uint(in.uv.y * float(p.height)), p.height - 1U);
    const uint px = pixels[in.view * p.eye_stride + y * p.width + x];
    const float3 srgb = float3(px & 0xFFU, (px >> 8U) & 0xFFU, (px >> 16U) & 0xFFU) * (1.0f / 255.0f);
    // Exact inverse of LoomWorldTrace's sqrtf gamma encode so sRGB drawable matches bit-for-bit.
    return half4(half3(srgb * srgb), 1.0h);
}
