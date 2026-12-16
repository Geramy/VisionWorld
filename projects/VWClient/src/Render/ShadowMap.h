#pragma once

#include <VWClient/Render/ShaderTypes.h>

#include <metal_stdlib>

/// Samples the 2048x2048 directional 3D shadow map with normal-offset bias and 4-tap hardware PCF.
/// Returns 1.0 when fully lit by the sun, 0.0 when occluded by another object.
static inline float shadow_visibility(metal::depth2d<float> shadow_map,
                                      constant VWSceneUniforms& scene,
                                      float3 world, float3 normal) {
    using namespace metal;
    if (scene.shadow_strength <= 0.0f) {
        return 1.0f;
    }
    const float ndotl = dot(normal, scene.sun_direction);
    if (ndotl <= 0.0f) {
        return 0.0f;
    }
    const float slope = 1.0f - saturate(ndotl);
    const float3 biased = world + normal * (0.04f + 0.08f * slope) + scene.sun_direction * 0.02f;
    const float4 clip = scene.shadow_from_world * float4(biased, 1.0f);
    const float edge = max(abs(clip.x), abs(clip.y));
    if (edge >= 1.0f || clip.z <= 0.0f || clip.z >= 1.0f) {
        return 1.0f;
    }
    constexpr sampler kShadowSampler(coord::normalized, filter::linear,
                                     compare_func::less, address::clamp_to_edge);
    const float2 uv = float2(clip.x * 0.5f + 0.5f, 0.5f - clip.y * 0.5f);
    const float2 texel = float2(1.0f / float(shadow_map.get_width()),
                                1.0f / float(shadow_map.get_height()));
    const float z = clip.z;
    const float vis = 0.25f * (shadow_map.sample_compare(kShadowSampler, uv + texel * float2(-0.5f, -0.5f), z) +
                               shadow_map.sample_compare(kShadowSampler, uv + texel * float2( 0.5f, -0.5f), z) +
                               shadow_map.sample_compare(kShadowSampler, uv + texel * float2(-0.5f,  0.5f), z) +
                               shadow_map.sample_compare(kShadowSampler, uv + texel * float2( 0.5f,  0.5f), z));
    const float fade = smoothstep(0.88f, 0.99f, edge);
    return mix(mix(1.0f, vis, scene.shadow_strength), 1.0f, fade);
}
