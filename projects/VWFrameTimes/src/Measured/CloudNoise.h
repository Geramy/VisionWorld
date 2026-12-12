#pragma once

#include <metal_stdlib>

// Noise that repeats exactly and gives every headset the same numbers, so that
// everyone sees the same clouds. It uses whole numbers wherever it can.

/// Random but repeatable, from 0 to 1.
inline float cell_value(uint3 cell, uint seed) {
    uint mixed = cell.x * 0x8DA6B343u ^ cell.y * 0xD8163841u ^ cell.z * 0xCB1AB31Fu ^ seed * 0x9E3779B9u;
    mixed = (mixed ^ (mixed >> 15)) * 0x2C1B3C6Du;
    mixed = (mixed ^ (mixed >> 12)) * 0x297A2D39u;
    return float((mixed ^ (mixed >> 15)) >> 8) / 16777216.0;
}

/// Smooth values from 0 to 1 that repeat after `period` cells each way.
inline float repeating_noise(float3 point, uint3 period, uint seed) {
    const float3 whole = metal::floor(point);
    const float3 part = point - whole;
    const float3 t = part * part * (3.0 - 2.0 * part);
    const uint3 low = uint3(whole) % period;
    const uint3 high = (low + 1) % period;
    const float4 values = metal::mix(
        float4(cell_value(uint3(low.x, low.y, low.z), seed), cell_value(uint3(high.x, low.y, low.z), seed),
               cell_value(uint3(low.x, high.y, low.z), seed), cell_value(uint3(high.x, high.y, low.z), seed)),
        float4(cell_value(uint3(low.x, low.y, high.z), seed), cell_value(uint3(high.x, low.y, high.z), seed),
               cell_value(uint3(low.x, high.y, high.z), seed), cell_value(uint3(high.x, high.y, high.z), seed)),
        t.z);
    return metal::mix(metal::mix(values.x, values.y, t.x), metal::mix(values.z, values.w, t.x), t.y);
}
