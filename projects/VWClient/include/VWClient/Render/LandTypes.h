#pragma once

// Shared by C++ and Metal, so both sides agree on every byte.

#include <simd/simd.h>

/// The grid of a chunk of the server's land; see LandMesh.
enum VWLandGrid { VWLandPointsPerSide = 129 };

/// Where bare rock begins; see BareRock, which explains the names.
#define VW_ROCK_FROM_METRES 92.0F
#define VW_ROCK_STEEP_METRES 150.0F
#define VW_ROCK_UPRIGHT 0.80F
#define VW_ROCK_NOISE_METRES 2.5F

/// One point of near or far land. Its number tells its place.
struct VWLandVertex {
    float height;
    float rise_x;
    float rise_z;
};

/// How a piece of land lies in the scene; see PieceShape, which explains the names.
struct VWLandPiece {
    simd_float3 corner;
    simd_float3 column;
    simd_float3 row;
    simd_float3 column_bend;
    simd_float3 row_bend;
    simd_float3 twist;
    simd_float3 up;
    simd_float3 up_column;
    simd_float3 up_row;
    /// The level of the sea, as the heights of the piece count it.
    float sea_height;
    /// From point to point, on average.
    float metres_apart;
    /// Where it lies in the pictures of KeptGroundPictures, which fills this in, in cells.
    simd_float2 kept_corner;
};

/// Bits in the number of a point of far land; see FarMesh. The others count its points, or those along a side.
enum VWFarPoint { VWFarAlongSide = 0x4000, VWFarHangs = 0x8000 };

/// What is drawn of a block of far land: its number, for a skirt also the side times 64, and this bit for a
/// deep one.
enum VWFarBlock { VWFarBlockSides = 64, VWFarDeep = 0x8000 };

/// The grid of FarMesh, and of FarSeams.
enum VWFarGrid { VWFarBlocksPerSide = 8, VWFarCellsPerBlock = 16, VWFarSeamsPerSide = 10, VWFarWidestCells = 16 };

/// The steepest land that the picture of a tile can tell, in metres for each metre.
#define VW_FAR_MOST_RISE 8.0F

/// One tile of far land. Its picture has the height from 0 for `lowest` to 1 for `height` metres above it,
/// and the rise along x and z from -VW_FAR_MOST_RISE to VW_FAR_MOST_RISE.
struct VWFarTile {
    struct VWLandPiece piece;
    float lowest;
    float height;
    /// See FarSeams::Table.
    unsigned char cells[VWFarSeamsPerSide * VWFarSeamsPerSide];
};
