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

/// This bit in the number of a point makes it hang below the land.
enum VWFarSkirt { VWFarSkirtHangs = 0x8000 };
