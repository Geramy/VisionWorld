#pragma once

// Shared by C++ and Metal, so both sides agree on every byte.

#include <simd/simd.h>

enum VWBufferIndex {
    VWBufferIndexVertices = 0,
    VWBufferIndexScene = 1,
};

struct VWTerrainVertex {
    simd_float3 position;
    simd_float3 normal;
};

struct VWViewUniforms {
    simd_float4x4 projection_from_world;
    simd_float4x4 world_from_clip;
    simd_float3 eye_position;
};

struct VWSceneUniforms {
    /// One for each eye.
    struct VWViewUniforms views[2];
    simd_float3 sun_direction;
    float sea_level;
    float time_seconds;
};
