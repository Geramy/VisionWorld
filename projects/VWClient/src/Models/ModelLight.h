#pragma once

#include "../Render/Clouds.h"

struct ModelSurface {
    float3 color;
    float3 glow;
    float roughness;
    float metal;
    /// How much light of the sky comes into its corners.
    float shade;
};

/// The direction of the surface with the small slopes of its picture.
static inline float3 with_slopes(float3 normal, float3 world, float2 place, float3 slope) {
    const float3 world_x = metal::dfdx(world);
    const float3 world_y = metal::dfdy(world);
    const float2 place_x = metal::dfdx(place);
    const float2 place_y = metal::dfdy(place);
    const float3 across = metal::cross(world_y, normal);
    const float3 along = metal::cross(normal, world_x);
    const float3 right = across * place_x.x + along * place_y.x;
    // Pictures have their first row at the top.
    const float3 up = -(across * place_x.y + along * place_y.y);
    const float longest = metal::max(metal::dot(right, right), metal::dot(up, up));
    if (longest <= 0.0) {
        return normal;
    }
    return metal::normalize((right * slope.x + up * slope.y) / metal::sqrt(longest) + normal * slope.z);
}

/// What the eye sees of a point in sunlight, through the air.
static inline float3 lit(ModelSurface surface, float3 normal, float3 world, float sunlight, float3 eye, float3 sun) {
    using namespace metal;
    const float3 from_eye = world - eye;
    const float3 to_eye = -normalize(from_eye);
    const float3 from_ground = float3(0.10, 0.11, 0.05) * (0.5 - 0.5 * normal.y);
    const float edge = pow(1.0 - saturate(dot(normal, to_eye)), 5.0);
    const float straight = mix(0.04, 0.8, surface.metal);
    const float mirrors = straight + (1.0 - straight) * edge * (1.0 - surface.roughness);
    const float3 mirrored = reflect(-to_eye, normal);
    const float3 sky = mix(float3(0.10, 0.13, 0.05),
                           sky_color(float3(mirrored.x, abs(mirrored.y), mirrored.z), sun),
                           smoothstep(-surface.roughness - 0.02, surface.roughness + 0.02, mirrored.y));
    const float glint = pow(saturate(dot(normal, normalize(sun + to_eye))), mix(400.0, 8.0, surface.roughness)) *
                        mix(2.0, 0.1, surface.roughness) * sunlight;
    float3 color =
        surface.color * (daylight(normal, sun, sunlight) + from_ground) * (1.0 - mirrors) * surface.shade;
    // Metal dyes what it mirrors.
    color += (sky * mirrors * surface.shade + glint) * mix(float3(1.0), surface.color, surface.metal);
    return through_air(color + surface.glow, from_eye, sun);
}
