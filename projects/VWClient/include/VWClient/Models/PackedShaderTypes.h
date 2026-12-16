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

/// Per-part animated transform bound to the vertex stage for imported models.
struct VWPartPose {
    /// Hinge/gimbal pivot in unit-cube space [-0.5, 0.5]^3.
    simd_float3 pivot;
    /// Translation delta in unit-cube space (normalized by box.size).
    simd_float3 offset;
    /// Rotation quaternion (x, y, z, w) applied in scaled metres around `pivot * size`.
    simd_float4 turn;
};
static_assert(sizeof(struct VWPartPose) == 48, "Metal and C++ must agree");
