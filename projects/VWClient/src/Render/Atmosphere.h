#pragma once

#include <metal_stdlib>

// The colour of the air. Land and sea fade into it with distance.

inline float3 sky_color(float3 direction, float3 sun) {
    const float height = metal::saturate(direction.y);
    const float3 color = metal::mix(float3(0.62, 0.74, 0.84), float3(0.10, 0.27, 0.58),
                                    metal::pow(height, 0.55));
    const float facing = metal::saturate(metal::dot(direction, sun));
    return color + float3(1.0, 0.85, 0.6) * (metal::pow(facing, 12.0) * 0.12 +
                                             metal::smoothstep(0.9994, 0.9998, facing) * 4.0);
}

/// What reaches a surface from the sun and from the sky around it. `sunlight` is the
/// share of the sun that the clouds let through.
inline float3 daylight(float3 normal, float3 sun, float sunlight) {
    return float3(1.0, 0.93, 0.80) * 1.15 * sunlight * metal::saturate(metal::dot(normal, sun)) +
           float3(0.30, 0.38, 0.50) * (0.5 + 0.5 * normal.y);
}

/// How much of a colour is left after so many metres of air. Behind the first hills it
/// fades faster, so that a mountain looks further away than they do, and then slower again,
/// so that far coasts still show.
inline float clearness(float distance) {
    const float behind = metal::max(distance - 600.0, 0.0);
    return metal::exp(-distance * 0.0004 - 0.9 * behind / (behind + 900.0));
}

/// The colour of water that light comes through from above, `under` metres below its surface.
inline float3 water_color(float3 direction, float under) {
    const float light = metal::exp(-under * 0.08) * (0.55 + 0.45 * direction.y);
    return float3(0.02, 0.22, 0.28) * light;
}

/// What is left of a colour after the water between it and the eyes. Red goes first.
inline float3 through_water(float3 color, float3 from_eye, float under) {
    const float distance = metal::length(from_eye);
    const float3 direction = from_eye / distance;
    const float up = metal::max(direction.y, 0.001);
    const float wet = metal::min(distance, under / up);
    const float3 clear = metal::exp(-wet * float3(0.38, 0.11, 0.08));
    return metal::mix(water_color(direction, under), color, clear);
}

/// What reaches the eyes through the air, or through the water when they are in it.
inline float3 through_air(float3 color, float3 from_eye, float3 sun, float under) {
    if (under > 0.0) {
        return through_water(color, from_eye, under);
    }
    const float distance = metal::length(from_eye);
    const float3 direction = from_eye / distance;
    const float3 level = metal::normalize(float3(direction.x, 0.02, direction.z));
    return metal::mix(sky_color(level, sun), color, clearness(distance));
}
