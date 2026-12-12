#pragma once

#include <metal_stdlib>

// Random but repeatable patterns.

/// The same on every headset, which sin() would not be.
inline float hash(float2 cell) {
    float3 mixed = metal::fract(cell.xyx * 0.1031);
    mixed += metal::dot(mixed, mixed.yzx + 33.33);
    return metal::fract((mixed.x + mixed.y) * mixed.z);
}

/// Smooth values from 0 to 1, one bump per unit. It repeats after `period` units each way.
inline float repeating_noise(float2 point, float period) {
    const float2 cell = metal::floor(point);
    const float2 t = metal::smoothstep(0.0, 1.0, point - cell);
    const float2 low = cell - period * metal::floor(cell / period);
    const float2 high = metal::select(low + 1.0, float2(0.0), low + 1.0 >= period);
    return metal::mix(metal::mix(hash(low), hash(float2(high.x, low.y)), t.x),
                      metal::mix(hash(float2(low.x, high.y)), hash(high), t.x), t.y);
}
