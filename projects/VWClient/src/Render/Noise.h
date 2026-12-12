#pragma once

#include <metal_stdlib>

// Random but repeatable patterns.

inline float hash(float2 cell) {
    return metal::fract(metal::sin(metal::dot(cell, float2(127.1, 311.7))) * 43758.5453);
}

/// Smooth values from 0 to 1, one bump per unit.
inline float noise(float2 point) {
    const float2 cell = metal::floor(point);
    const float2 t = metal::smoothstep(0.0, 1.0, metal::fract(point));
    return metal::mix(metal::mix(hash(cell), hash(cell + float2(1, 0)), t.x),
                      metal::mix(hash(cell + float2(0, 1)), hash(cell + float2(1, 1)), t.x), t.y);
}

/// Noise with finer and finer detail on top.
inline float layered_noise(float2 point, int layers) {
    float sum = 0.0;
    float strength = 0.5;
    for (int i = 0; i < layers; ++i) {
        sum += noise(point) * strength;
        point = float2(point.x * 1.6 + point.y * 1.2, point.y * 1.6 - point.x * 1.2) + 17.0;
        strength *= 0.5;
    }
    return sum;
}
