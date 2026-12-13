#pragma once

#include <metal_stdlib>

/// `turn` is a quaternion with the real part last.
static inline float3 turned(float4 turn, float3 way) {
    const float3 twice = 2.0 * metal::cross(turn.xyz, way);
    return way + turn.w * twice + metal::cross(turn.xyz, twice);
}
