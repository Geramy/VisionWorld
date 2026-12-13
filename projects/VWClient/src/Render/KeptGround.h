#pragma once

#include <VWClient/Render/KeptGroundTypes.h>

#include "Ground.h"

// The look of the server's land. What can be worked out once and is not too fine for a picture
// is read from those of KeptGroundPictures: which kinds of ground there are, and near the
// player the tiles of one size. The pixel adds all other tiles.

/// All soft kinds of ground show the same tiles at this level, so one picture does for all.
/// How strongly they show depends on the kind and the distance, which is for the pixel to say.
constant int kKeptLevel = 1;

/// Where a pixel lies in the pictures, and how that changes from pixel to pixel, as in GroundPlace.
struct KeptPlace {
    float2 cells;
    float2 across;
    float2 down;
};

struct KeptPictures {
    metal::texture2d_array<half> shares [[texture(VWTextureIndexKeptShares)]];
    metal::texture2d_array<half> tiles [[texture(VWTextureIndexKeptTiles)]];

    /// Over this share of its width a ring goes over into the next one, spot by spot, which costs no second look. At a sharp edge a line
    /// would go around the player, as each ring is a little less sharp than the one inside it.
    static constant constexpr float kSoftEdge = 0.3;

    /// A number from 0 to 1 for each spot of the ground 3 cm wide, which stays as the player walks.
    static float grain(float2 place) {
        constexpr float kPerCell = 32.0;
        return metal::fract(52.9829 * metal::fract(metal::dot(metal::floor(place * kPerCell), float2(0.06711, 0.00584))));
    }

    /// The ring that shows `place`, which counts like VWKeptGround::middle. VWKeptRings for none, also where
    /// that ring is not made yet: the points of a wider one are too far apart for what lies nearer.
    static uint ring_at(constant VWKeptGround& kept, float2 place) {
        const float2 away = metal::abs(place - kept.middle);
        float cells = metal::max(away.x, away.y);
        // Only while there are tiles: those make the line. Wider rings differ in how much snow a steep mountain has, and spots of
        // both would be seen there.
        if (cells < VW_KEPT_REACH_CELLS * float(1u << (VWKeptTileRings - 1))) {
            cells *= 1.0 + kSoftEdge * grain(place + kept.offset);
        }
        float edge = VW_KEPT_REACH_CELLS;
        uint ring = 0;
        while (ring < VWKeptRings && cells >= edge) {
            edge *= 2.0;
            ++ring;
        }
        return ring < VWKeptRings && cells < kept.reach[ring] ? ring : uint(VWKeptRings);
    }

    half4 read_shares(constant VWKeptGround& kept, uint ring, KeptPlace place) const {
        constexpr metal::sampler around(metal::address::repeat, metal::filter::linear, metal::max_anisotropy(8));
        return read(shares, around, kept, ring, place, 1.0);
    }
    /// As softly as read_stored(). Read sharply, the ground would flicker and look sharper up to where they end.
    half4 read_tiles(metal::sampler tiled, constant VWKeptGround& kept, uint ring, KeptPlace place) const {
        return read(tiles, tiled, kept, ring, place, kGroundSoftness);
    }

private:
    static half4 read(metal::texture2d_array<half> picture, metal::sampler around, constant VWKeptGround& kept,
                      uint ring, KeptPlace place, float blur) {
        const float per_cell = 1.0 / (8.0 * float(1u << ring));
        const metal::gradient2d change(place.across * per_cell * blur, place.down * per_cell * blur);
        return picture.sample(around, (place.cells + kept.offset) * per_cell, ring, change);
    }
};

template <typename Kinds>
inline GroundSurface kept_ground(GroundTextures textures, KeptPictures pictures, constant VWKeptGround& kept,
                                 KeptPlace kept_place, GroundPlace place, float height_above_sea, float3 normal, float distance) {
    const uint ring = KeptPictures::ring_at(kept, kept_place.cells);
    // Far away, or just after a jump, no picture is there yet. Then the pixel works it out itself.
    const half4 shares = ring < VWKeptRings ? pictures.read_shares(kept, ring, kept_place)
                                            : half4(ground_shares(textures.noise, (place.world + place.offset).xz,
                                                                  height_above_sea, normal.y));
    KnownGround known;
    if (ring < VWKeptTileRings) {
        known.wide_level = kKeptLevel;
        if (distance > kGroundWideFromMetres) {
            known.wide = pictures.read_tiles(textures.tiled, kept, ring, kept_place);
        }
    }
    return ground_surface<Kinds>(textures, shares, lies_in_snow(height_above_sea), known, place, normal, distance);
}
