#pragma once

#include <metal_stdlib>

#include "Atmosphere.h"
#include "Noise.h"

// Fair-weather clouds, so far up that both eyes see them in the same direction.

/// How thick the cloud is above a place on the cloud layer, from 0 to 1.
inline float cloud_at(float2 place, int layers) {
    return metal::smoothstep(0.50, 0.78, layered_noise(place, layers));
}

/// The sky in a direction, with clouds that drift with the wind.
inline float3 cloudy_sky(float3 direction, float3 sun, float time_seconds) {
    const float3 clear = sky_color(direction, sun);
    // Low clouds are far away. They melt into the haze before they get too small.
    const float shown = metal::smoothstep(0.03, 0.22, direction.y);
    if (shown <= 0.0) {
        return clear;
    }
    const float2 wind = float2(0.0060, 0.0025) * time_seconds;
    const float2 place = direction.xz / (direction.y + 0.10) * 1.5 + wind;
    const float thickness = cloud_at(place, 5);
    if (thickness <= 0.0) {
        return clear;
    }

    // Cloud between here and the sun casts shade on this part.
    const float shade = cloud_at(place + metal::normalize(sun.xz) * 0.16, 3);
    const float light = metal::exp(-0.8 * shade - 0.3 * thickness);
    const float facing = metal::saturate(metal::dot(direction, sun));
    const float3 color = metal::mix(float3(0.50, 0.57, 0.67), float3(1.0, 0.97, 0.92), light) +
                         float3(1.0, 0.85, 0.6) * metal::pow(facing, 16.0) * 0.35 * light;
    return metal::mix(clear, color, shown * thickness * 0.92);
}
