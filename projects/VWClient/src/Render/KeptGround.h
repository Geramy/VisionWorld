#pragma once

#include <VWClient/Render/KeptGroundTypes.h>

#include "Ground.h"

// The look of the server's land. What can be worked out once and is not too fine for a picture
// is read from those of KeptGroundPictures: which kinds of ground there are, and near the
// player the tiles of one size. The pixel adds all other tiles.

/// All soft kinds of ground show the same tiles at this level, so one picture does for all.
/// How strongly they show depends on the kind and the distance, which is for the pixel to say.
constant int kKeptLevel = 1;

/// Where a pixel lies in the pictures, and how that changes from pixel to pixel.
struct KeptPlace {
    float2 cells;
    float2 across;
    float2 down;
};

struct KeptPictures {
    metal::texture2d_array<half> shares [[texture(VWTextureIndexKeptShares)]];
    metal::texture2d_array<half> tiles [[texture(VWTextureIndexKeptTiles)]];

    /// The finest ring that reaches as far as `place`, which counts like VWKeptGround::middle. VWKeptRings for none, also
    /// where a finer one belongs that is not made yet: the points of a wide ring are too far
    /// apart for what lies nearer.
    static uint ring_at(constant VWKeptGround& kept, float2 place) {
        const float2 away = metal::abs(place - kept.middle);
        const float cells = metal::max(away.x, away.y);
        // So far a ring reaches at least once it is made.
        float complete = VW_KEPT_REACH_CELLS;
        uint ring = 0;
        while (ring < VWKeptRings && cells >= kept.reach[ring]) {
            if (cells < complete) {
                return VWKeptRings;
            }
            complete *= 2.0;
            ++ring;
        }
        return ring;
    }

    static half4 read(metal::texture2d_array<half> picture, constant VWKeptGround& kept, uint ring,
                       KeptPlace place) {
        constexpr metal::sampler around(metal::address::repeat, metal::filter::linear, metal::max_anisotropy(8));
        const float per_cell = 1.0 / (8.0 * float(1u << ring));
        const metal::gradient2d change(place.across * per_cell, place.down * per_cell);
        return picture.sample(around, (place.cells + kept.offset) * per_cell, ring, change);
    }
};

template <typename Kinds>
inline GroundSurface kept_ground(GroundTextures textures, KeptPictures pictures, constant VWKeptGround& kept,
                                 KeptPlace kept_place, GroundPlace place, float height_above_sea, float3 normal, float distance) {
    const uint ring = KeptPictures::ring_at(kept, kept_place.cells);
    // Far away, or just after a jump, no picture is there yet. Then the pixel works it out itself.
    const half4 shares = ring < VWKeptRings ? KeptPictures::read(pictures.shares, kept, ring, kept_place)
                                            : half4(ground_shares(textures.noise, (place.world + place.offset).xz,
                                                                  height_above_sea, normal.y));
    KnownGround known;
    if (ring < VWKeptTileRings) {
        known.wide_level = kKeptLevel;
        if (distance > kGroundWideFromMetres) {
            known.wide = KeptPictures::read(pictures.tiles, kept, ring, kept_place);
        }
    }
    return ground_surface<Kinds>(textures, shares, lies_in_snow(height_above_sea), known, place, normal, distance);
}
