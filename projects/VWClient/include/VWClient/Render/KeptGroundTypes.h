#pragma once

// Shared by C++ and Metal, so both sides agree on every byte.

#include <simd/simd.h>

/// The rings of KeptGround, and the points along a side of the picture that holds each.
enum VWKeptGroundSize { VWKeptRings = 9, VWKeptPoints = 1024 };

/// So many of the finest rings also hold the wide tiles of the ground; see KeptGround.h.
enum VWKeptTiles { VWKeptTileRings = 2 };

/// The buffers of the pass that makes them.
enum VWKeptBuffer { VWKeptBufferPoints, VWKeptBufferPiece, VWKeptBufferTile };

/// The finest ring reaches at least so many cells when it is complete, and each next one twice as far.
/// It is half as wide as its picture, less half a tile, as it moves in steps of whole tiles.
#define VW_KEPT_REACH_CELLS 3.75F

/// One tile to make; see KeptTile.
struct VWKeptTile {
    /// Its first point in the picture of its ring.
    simd_uint2 at;
    unsigned int ring;
    float cells_per_point;
    /// From the corner of its piece, in cells.
    simd_float2 in_piece;
    /// As in VWSceneUniforms.
    simd_float2 ground_offset;
};

/// Where the pictures of the ground lie in this frame.
struct VWKeptGround {
    /// The player, in cells as VWLandPiece::kept_corner counts them.
    simd_float2 middle;
    /// Added to such a place, this gives the place in the pictures.
    simd_float2 offset;
    /// Each ring can be used up to here from the middle, along x and along z.
    float reach[VWKeptRings];
};
