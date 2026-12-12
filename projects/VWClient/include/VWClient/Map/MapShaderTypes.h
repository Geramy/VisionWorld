#pragma once

// Shared by C++ and Metal, so both sides agree on every byte. The scene itself comes
// in VWBufferIndexScene; see ShaderTypes.h.

#include <simd/simd.h>

enum VWMapBufferIndex {
    VWMapBufferIndexSheet = 2,
    VWMapBufferIndexCorner = 3,
    VWMapBufferIndexDisc = 4,
    VWMapBufferIndexMarks = 5,
    VWMapBufferIndexTile = 6,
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
    /// Which way up is for the player's own mark.
    simd_float2 self_up;
    /// Cities are drawn as squares: how many there are from the centre to the rim, or 0,
    /// and where in its square the centre is.
    float squares;
    simd_float2 in_square;
    /// Not 0 when it is fixed in the player's view and does not hang in their room.
    unsigned int is_in_view;
};

/// A tile of the land overview, drawn from above.
struct VWMapTile {
    /// The corner with the lowest x and z, in metres from the middle of the sheet.
    simd_float2 corner;
    float metres;
    /// From one height to the next.
    float step;
    /// How much steeper slopes look than they are.
    float steeper;
    /// How many heights to each side count for a place, so that a wide view shows ranges of
    /// hills and not every top.
    float spread;
};

/// The kinds of MapMark, in the same order.
enum VWMapMarkKind {
    VWMapMarkPerson = 0,
    VWMapMarkNorth = 1,
    VWMapMarkSelf = 2,
    VWMapMarkClose = 3,
    VWMapMarkMarked = 4,
};

struct VWMapMark {
    simd_float2 place;
    float size;
    unsigned int kind;
};
