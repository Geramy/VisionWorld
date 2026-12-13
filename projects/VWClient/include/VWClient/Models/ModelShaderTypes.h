#pragma once

// Shared by C++ and Metal, so both sides agree on every byte.

#include <simd/simd.h>

/// One point of a model from a file. Small, as a model may have a million of them.
struct VWModelPoint {
    float place[3];
    float normal[3];
    float picture[2];
    /// Red, green and blue that the material is dyed with, from the lowest byte up.
    unsigned int dye;
};

struct VWModelMaterial {
    /// Amounts of light, and how solid it is.
    simd_float4 color;
    simd_float3 glow;
    float metal;
    float roughness;
    /// Where it is less solid than this, there is nothing.
    float cut_below;
    unsigned int has_color_picture;
    unsigned int has_slope_picture;
};
