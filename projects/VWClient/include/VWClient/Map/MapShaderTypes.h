#pragma once

// Shared by C++ and Metal, so both sides agree on every byte. See also ShaderTypes.h.

#include <VWClient/Render/ShaderPlaces.h>
#include <VWClient/Render/ShaderTypes.h>

#include <simd/simd.h>

/// The square of land that is drawn from above.
struct VWMapSheet {
    simd_float2 middle;
    float metres;
    float sea_level;
    /// As in VWSceneUniforms.
    simd_float2 ground_offset;
};

/// The round map, in the space of VWBufferIndexFlatSpace.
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
    /// 1 shows the land and 0 a plain dark disc.
    float land;
    float opacity;
};

/// A tile of the land overview, drawn from above.
struct VWMapTile {
    /// Seen from the middle of the sheet.
    struct VWLandPiece piece;
    /// How much steeper slopes look than they are.
    float steeper;
    /// How many heights to each side count for a place, so that a wide view shows ranges of
    /// hills and not every top.
    float spread;
};

/// Land of the player inside a city. All lengths are in metres.
struct VWMapArea {
    /// The corner of the city with the lowest x and z, from the middle of the sheet, and
    /// where its x and z lead, each 1 long.
    simd_float2 city;
    simd_float2 along_x;
    simd_float2 along_z;
    /// The smallest rectangle around the land, from that corner.
    simd_float2 lowest;
    simd_float2 highest;
    /// The side of a tile.
    float tile;
    float pixel;
    /// Not 0 when it belongs to a group.
    unsigned int is_shared;
    /// A bit for each tile, as in land::TileSet.
    simd_uint2 rows[64];
    /// All land of the player and their groups in this city.
    simd_uint2 own_rows[64];
};

/// The same as CityLook.
enum VWMapCityLook {
    VWMapCityPartlyFree = 1,
    VWMapCityTaken = 2,
    VWMapCityOwn = 3,
    VWMapCityForAll = 4,
};

/// Who has a city.
struct VWMapCity {
    /// The corner with the lowest x and z, in metres from the middle of the sheet, and the
    /// ways from there to its two neighbours.
    simd_float2 corner;
    simd_float2 along_x;
    simd_float2 along_z;
    /// How wide it is in pixels.
    float pixels;
    unsigned int look;
};

/// The kinds of MapMark, in the same order.
enum VWMapMarkKind {
    VWMapMarkPerson = 0,
    VWMapMarkNorth = 1,
    VWMapMarkSelf = 2,
    VWMapMarkClose = 3,
    VWMapMarkMarked = 4,
    VWMapMarkZoomIn = 5,
    VWMapMarkZoomOut = 6,
    VWMapMarkLand = 7,
};

struct VWMapMark {
    simd_float2 place;
    float size;
    unsigned int kind;
};
