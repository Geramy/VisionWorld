#pragma once

// Shared by C++ and Metal, so both sides agree on every byte.

#include <simd/simd.h>

/// The rings of KeptGround, and the points along a side of the picture that holds each.
enum VWKeptGroundSize { VWKeptRings = 9, VWKeptPoints = 1024 };

/// So many of the finest rings also hold the wide tiles of the ground; see KeptGround.h.
enum VWKeptTiles { VWKeptTileRings = 2 };

/// The finest ring reaches at least this far when it is complete, and each next one twice as far.
/// It is half as wide as its picture, less half a tile, as it moves in steps of whole tiles.
#define VW_KEPT_REACH_METRES 3.75F

/// One tile to make; see KeptTile.
struct VWKeptTile {
    /// Its first point in the picture of its ring.
    simd_uint2 at;
    unsigned int ring;
    float metres_per_point;
    /// From the corner of its chunk, in metres.
    simd_float2 in_chunk;
    /// Where its corner lies in the pattern of the ground.
    simd_float2 place;
    /// The level of the sea, as the heights of the chunk count it.
    float sea_height;
};

/// Where the pictures of the ground lie in this frame.
struct VWKeptGround {
    /// The player, in the scene.
    simd_float2 middle;
    /// Added to a place in the scene, this gives the place in the pictures, in metres.
    simd_float2 offset;
    /// Each ring can be used up to here from the middle, along x and along z.
    float reach[VWKeptRings];
};
