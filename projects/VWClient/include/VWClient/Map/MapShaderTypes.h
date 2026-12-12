#pragma once

// Shared by C++ and Metal, so both sides agree on every byte. The scene itself comes
// in VWBufferIndexScene; see ShaderTypes.h.

#include <simd/simd.h>

enum VWMapBufferIndex {
    VWMapBufferIndexSheet = 2,
    VWMapBufferIndexCorner = 3,
    VWMapBufferIndexDisc = 4,
    VWMapBufferIndexMarks = 5,
};

/// The square of land that is drawn from above.
struct VWMapSheet {
    simd_float2 middle;
    float metres;
    float sea_level;
    /// As in VWSceneUniforms.
    simd_float2 ground_offset;
};

/// The round map in the world.
struct VWMapDisc {
    simd_float3 centre;
    /// From the centre to the rim.
    simd_float3 right;
    simd_float3 up;
    /// Where the sheet is read in the centre, and how that changes towards the rim.
    simd_float2 sheet_centre;
    simd_float2 sheet_right;
    simd_float2 sheet_up;
};

/// The kinds of MapMark, in the same order.
enum VWMapMarkKind {
    VWMapMarkPerson = 0,
    VWMapMarkNorth = 1,
    VWMapMarkSelf = 2,
};

struct VWMapMark {
    simd_float2 place;
    float size;
    unsigned int kind;
};
