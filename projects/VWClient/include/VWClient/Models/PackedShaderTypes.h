#pragma once

// Shared by C++ and Metal, so both sides agree on every byte.

#include <VWClient/Render/MaterialShaderTypes.h>

/// The same bytes as vw::wire::ModelPoint in schemas/models/ModelFile.fbs, which explains them.
struct VWPackedPoint {
    unsigned short place[3];
    unsigned short material;
    short normal[2];
    unsigned short picture[2];
    unsigned int dye;
};

struct VWPackedMaterial {
    VWMaterial look;
    simd_float2 picture_low;
    simd_float2 picture_size;
};
