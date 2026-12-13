#pragma once

// Shared by C++ and Metal, so both sides agree on every byte.

#include <simd/simd.h>

#ifdef __METAL_VERSION__
typedef metal::packed_float3 VWPacked3;
#else
typedef struct {
    float x, y, z;
} VWPacked3;
#endif

/// One point of a shape that fills the box from -0.5 to 0.5 on each side.
struct VWThingPoint {
    simd_float3 place;
    simd_float3 normal;
};

/// Something that a person built. The same as SceneInstance.
struct VWThing {
    /// Its middle.
    VWPacked3 place;
    /// The number of things::Material.
    unsigned int material;
    /// As a quaternion, with the real part last.
    simd_float4 turn;
    /// Before it is turned.
    VWPacked3 size;
    /// Red, green and blue, 8 bits each, with red the highest, which its material is painted with.
    unsigned int color;
};
static_assert(sizeof(struct VWThing) == 48, "Metal and C++ must agree");

/// Shadows lie flat, so from the eyes of a person they soon become a line. They fade out
/// before that, from about 8 pixels of a headset to 4, and end here.
#define VW_FURTHEST_SHADOW 90.0F

/// What a thing keeps from the sun.
struct VWThingShadow {
    struct VWThing thing;
    /// Where its middle throws its shadow.
    simd_float3 ground;
    simd_float3 ground_normal;
    /// From there to the sides of the rectangle that its shadow fills, as x and z.
    simd_float2 along;
    simd_float2 across;
    /// The number of things::Shape.
    unsigned int shape;
};
