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
