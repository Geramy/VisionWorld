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

/// What the land gives back to what hangs over it: to a ceiling, or to the lower side of a bench. It is warm
/// and nearly grey, as green light would make every room look olive.
constant float3 kLightFromGround = float3(0.115, 0.10, 0.08);

/// What reaches a surface from the sun and from the sky around it. `sunlight` is the
/// share of the sun that the clouds let through.
inline float3 daylight(float3 normal, float3 sun, float sunlight) {
    return float3(1.0, 0.93, 0.80) * 1.15 * sunlight * metal::saturate(metal::dot(normal, sun)) +
           float3(0.30, 0.38, 0.50) * (0.5 + 0.5 * normal.y);
}
inline half3 daylight(half3 normal, half3 sun, half sunlight) {
    return half3(1.15h, 1.0695h, 0.92h) * sunlight * metal::saturate(metal::dot(normal, sun)) +
           half3(0.30h, 0.38h, 0.50h) * (0.5h + 0.5h * normal.y);
}

/// How much of a colour is left after so many metres of air. Behind the first hills it
/// fades faster, so that a mountain looks further away than they do, and then slower again,
/// so that far coasts still show.
inline float clearness(float distance) {
    const float behind = metal::max(distance - 600.0, 0.0);
    return metal::exp(-distance * 0.0004 - 0.9 * behind / (behind + 900.0));
}

/// What the air adds to a colour on the way to the eye, and how much of the colour is left. It
/// changes so slowly that the corners of small triangles may work it out for their pixels.
inline float4 air_between(float3 from_eye, float3 sun) {
    const float distance = metal::length(from_eye);
    const float3 direction = from_eye / distance;
    const float3 level = metal::normalize(float3(direction.x, 0.02, direction.z));
    const float left = clearness(distance);
    return float4(sky_color(level, sun) * (1.0 - left), left);
}

inline float3 through_air(float3 color, float3 from_eye, float3 sun) {
    const float4 air = air_between(from_eye, sun);
    return color * air.w + air.xyz;
}
