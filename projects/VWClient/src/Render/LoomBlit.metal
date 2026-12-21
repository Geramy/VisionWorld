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
    const float2 clip = float2((id << 1) & 2, id & 2) * 2.0 - 1.0;
    const float2 uv = float2(clip.x * 0.5 + 0.5, 0.5 - clip.y * 0.5);
    return {float4(clip, VW_FAR_DEPTH, 1.0), uv, view, 0, 0};
}

struct LoomBlitParams {
    uint width;
    uint height;
    uint eye_stride;
    uint use_fovea;
};

static inline float3 unpack_loom_lin(uint px) {
    const float3 s = float3(px & 0xFFU, (px >> 8U) & 0xFFU, (px >> 16U) & 0xFFU) * (1.0f / 255.0f);
    // Exact inverse of LoomWorldTrace's sqrtf gamma encode so sRGB drawable matches bit-for-bit.
    return s * s;
}

fragment half4 loom_blit_fragment(LoomBlitFragment in [[stage_in]],
                                  device const uint* pixels [[buffer(0)]],
                                  constant LoomBlitParams& p [[buffer(1)]],
                                  constant float* fovea_lut [[buffer(2)]]) {
    float2 puv = saturate(in.uv);
    if (p.use_fovea != 0U) {
        const uint base = in.view * 258U;
        const float su = puv.x * 128.0f;
        const float sv = puv.y * 128.0f;
        const uint iu = min(uint(su), 127U);
        const uint iv = min(uint(sv), 127U);
        puv.x = mix(fovea_lut[base + iu], fovea_lut[base + iu + 1U], su - float(iu));
        puv.y = mix(fovea_lut[base + 129U + iv], fovea_lut[base + 129U + iv + 1U], sv - float(iv));
    }
    const float fx = clamp(puv.x * float(p.width) - 0.5f, 0.0f, float(p.width - 1U));
    const float fy = clamp(puv.y * float(p.height) - 0.5f, 0.0f, float(p.height - 1U));
    const uint x0 = uint(fx);
    const uint y0 = uint(fy);
    const uint x1 = min(x0 + 1U, p.width - 1U);
    const uint y1 = min(y0 + 1U, p.height - 1U);
    const float tx = fx - float(x0);
    const float ty = fy - float(y0);
    const uint eye = in.view * p.eye_stride;
    const uint r0 = eye + y0 * p.width;
    const uint r1 = eye + y1 * p.width;
    const float3 c0 = mix(unpack_loom_lin(pixels[r0 + x0]), unpack_loom_lin(pixels[r0 + x1]), tx);
    const float3 c1 = mix(unpack_loom_lin(pixels[r1 + x0]), unpack_loom_lin(pixels[r1 + x1]), tx);
    return half4(half3(mix(c0, c1, ty)), 1.0h);
}

struct LoomGroundUnpackParams {
    uint slice;
    uint side;
    uint dst_offset;
    uint mip;
};

/// One-shot startup decoder: unpacks one slice+mip of ASTC `ground-detail.ktx` into flat RGBA8 `ChipMemory`.
kernel void loom_unpack_ground_mip(texture2d_array<half, access::sample> src [[texture(0)]],
                                   device uint* dst [[buffer(0)]],
                                   constant LoomGroundUnpackParams& p [[buffer(1)]],
                                   uint2 gid [[thread_position_in_grid]]) {
    if (gid.x >= p.side || gid.y >= p.side) { return; }
    constexpr sampler s(coord::normalized, filter::nearest, mip_filter::nearest);
    const float2 uv = (float2(gid) + 0.5f) / float(p.side);
    const float4 v = saturate(float4(src.sample(s, uv, p.slice, level(float(p.mip)))));
    const uint r = uint(v.r * 255.0f + 0.5f);
    const uint g = uint(v.g * 255.0f + 0.5f);
    const uint b = uint(v.b * 255.0f + 0.5f);
    const uint a = uint(v.a * 255.0f + 0.5f);
    dst[p.dst_offset + gid.y * p.side + gid.x] = r | (g << 8U) | (b << 16U) | (a << 24U);
}
