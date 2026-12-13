#pragma once

#include <VWClient/Render/ShaderTypes.h>

#include <metal_stdlib>

#include "GroundNoise.h"

// The textures of the ground, laid out at several sizes. Near the eye small tiles
// show every blade; further away tiles of 8 times the size take over. The distance
// picks the sizes, so the ground has detail for a giant and for a mouse.

/// Tiles this many metres wide are level 0. Each level is 8 times the one before.
constant float kGroundTileMetres = 1.0;
/// From this far on, level 1 begins to show next to level 0.
constant float kGroundWideFromMetres = 1.5;
constant int kFinestGroundLevel = -2;
constant int kCoarsestGroundLevel = 3;

/// Reads textures as if pixels were this much wider. It halves the flicker of blades
/// while walking and costs less than a tenth of the contrast.
constant float kGroundSoftness = 1.5;

struct GroundTextures {
    metal::texture2d_array<half> detail [[texture(VWTextureIndexGroundDetail)]];
    /// Reads more often or less for a pixel that looks along the ground, as the player chose.
    metal::sampler tiled [[sampler(VWSamplerIndexGround)]];
    GroundNoisePictures noise;
};

/// The sizes of tile that are shown together, and how strongly, from 0 to 1. Detail
/// fades out only once it is about as small as a pixel, and wider detail fades in
/// before, so no edge shows between the levels. From close by, level 0 always stays.
struct GroundLevels {
    static constant int kCount = 3;
    int levels[kCount];
    half shares[kCount];
};

inline GroundLevels ground_levels(float distance) {
    const float level = metal::clamp(metal::log2(distance / kGroundWideFromMetres) / 3.0,
                                     float(kFinestGroundLevel), float(kCoarsestGroundLevel));
    const int fine = int(metal::floor(level));
    const float part = level - float(fine);
    return {{fine, fine + 1, 0},
            {half(1.0 - metal::smoothstep(0.55, 1.0, part)),
             half(fine == -1 ? 1.0 : metal::smoothstep(0.0, 0.5, part)), half(fine < -1 ? 1.0 : 0.0)}};
}

/// Where a texture is read, with how fast that place changes from pixel to pixel.
struct GroundSpot {
    float2 place;
    float2 across;
    float2 down;
};

/// Neighbouring patches show different parts of the same tile, which hides that it
/// repeats. Two kinds of patch take turns; only where they meet are both read.
struct GroundPatches {
    float2 shift[2];
    half second_share;
};

inline float2 patch_shift(float number) {
    return metal::fract(float2(0.7549, 0.5698) * number);
}

/// `tiles` is the place in tiles. The patches are much smaller than a tile and
/// repeat after `period` tiles.
inline GroundPatches ground_patches(GroundNoisePictures pictures, int level, float2 tiles, float period) {
    // Closer than the length of an arm the pattern is too fine for a picture.
    const float noise = level < 0 ? repeating_noise(tiles, period)
                                  : pictures.quick_noise(VWGroundNoise(VWGroundNoisePatches + level), tiles, period);
    const float number = noise * 20.0;
    const float nearest_even = 2.0 * metal::round(number * 0.5);
    const float nearest_odd = 2.0 * metal::floor(number * 0.5) + 1.0;
    return {{patch_shift(nearest_even), patch_shift(nearest_odd)},
            half(metal::smoothstep(0.42, 0.58, metal::abs(number - nearest_even)))};
}

struct GroundDetail {
    /// To multiply the colour with; 1 on average.
    half3 color;
    /// How the surface leans along the two directions of the texture.
    half2 slope;
};

/// From what make_textures.py stores: a slope in red and alpha, and between them the brightness
/// and how far the color leans along the one line of hues on which the colors of a ground lie.
inline GroundDetail ground_detail(VWGround ground, half4 read) {
    constexpr half kMiddle = 128.0h / 255.0h;
    const half3 hue = ground == VWGroundGrass || ground == VWGroundWide ? half3(-0.31h, 0.81h, -0.50h)
                                                                       : half3(-0.65h, -0.10h, 0.75h);
    return {4.0h * (read.g + (read.b - kMiddle) * hue), (read.ra - kMiddle) * (255.0h / 127.0h)};
}

/// As it is stored; see ground_detail().
inline half4 read_stored(GroundTextures textures, VWGround ground, GroundSpot spot, GroundPatches patches) {
    const metal::gradient2d change(spot.across * kGroundSoftness, spot.down * kGroundSoftness);
    const half shares[] = {1.0h - patches.second_share, patches.second_share};
    half4 read = 0.0h;
#pragma clang loop unroll(full)
    for (int i = 0; i < 2; ++i) {
        if (shares[i] <= 0.0h) {
            continue;
        }
        const float2 place = spot.place + patches.shift[i];
        read += shares[i] * textures.detail.sample(textures.tiled, place, ground, change);
    }
    return read;
}

inline GroundDetail read_ground(GroundTextures textures, VWGround ground, GroundSpot spot, GroundPatches patches) {
    return ground_detail(ground, read_stored(textures, ground, spot, patches));
}
