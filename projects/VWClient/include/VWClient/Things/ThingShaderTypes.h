#pragma once

// Shared by C++ and Metal, so both sides agree on every byte.

#include <simd/simd.h>

/// One point of a shape that fills the box from -0.5 to 0.5 on each side.
struct VWThingPoint {
    simd_float3 place;
    simd_float3 normal;
};

/// Something that a person built.
struct VWThing {
    /// Its middle, and its size before it is turned.
    simd_float3 place;
    simd_float3 size;
    /// As a quaternion, with the real part last.
    simd_float4 turn;
    /// Linear red, green and blue, which its material is painted with.
    simd_float3 color;
    /// The number of things::Material.
    unsigned int material;
};

/// What a thing keeps from the sun.
struct VWThingShadow {
    struct VWThing thing;
    /// Where its middle throws its shadow.
    simd_float3 ground;
    simd_float3 ground_normal;
    /// From there to the sides of the rectangle that its shadow fills, as x and z.
    simd_float2 along;
    simd_float2 across;
    /// From 0 to 1. Less for one that is hardly seen.
    float strength;
    /// The number of things::Shape.
    unsigned int shape;
};
