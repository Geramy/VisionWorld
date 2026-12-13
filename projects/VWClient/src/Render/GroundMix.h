#pragma once

#include <VWClient/Render/ShaderTypes.h>

#include <metal_stdlib>

#include "GroundNoise.h"

// Which kinds of ground there are at a place, without any texture.

/// How much there is of every kind of ground at a place, adding up to 1, and the average
/// colour of each.
struct GroundMix {
    static constant int kKinds = 5;
    VWGround kinds[kKinds];
    float shares[kKinds];
    float3 colors[kKinds];
};

/// The average colour of a kind of ground. `broad` goes from 0 to 1 over the land.
inline float3 ground_color(VWGround ground, float broad) {
    switch (ground) {
        case VWGroundSand: return float3(0.60, 0.50, 0.33);
        case VWGroundSoil: return float3(0.19, 0.148, 0.10);
        case VWGroundRock: return float3(0.25, 0.23, 0.21);
        case VWGroundSnow: return float3(0.86, 0.90, 0.96);
        default: return metal::mix(float3(0.13, 0.22, 0.06), float3(0.25, 0.32, 0.11), broad);
    }
}

/// Picks the ground from its height, then lets steep slopes show bare rock.
/// Noise shifts the heights so the bands do not look like contour lines.
/// Gives how much there is of soil, of rock, and of sand or snow, of which the rest is grass,
/// and last how far the colour of the grass is from dark to light. All four change smoothly.
template <typename Noise>
inline float4 ground_shares(Noise source, float2 place, float height_above_sea, float upright) {
    const float broad = source.noise(VWGroundNoiseBroad, place * 0.0625, VWGroundPeriodMetres * 0.0625);
    const float height = height_above_sea + (broad - 0.5) * (2.0 * VW_ROCK_NOISE_METRES);

    const float land = metal::smoothstep(2.0, 4.0, height);
    // Steep places lose their grass and their snow further down than flat ones.
    const float exposed = height + (1.0 - upright) * VW_ROCK_STEEP_METRES;
    const float bare = metal::max(metal::smoothstep(VW_ROCK_FROM_METRES, 113.0, exposed),
                                  metal::smoothstep(VW_ROCK_UPRIGHT, 0.62, upright));
    const float white = metal::smoothstep(150.0, 185.0, height) * metal::smoothstep(0.66, 0.80, upright);
    const float patches = 0.78 * source.noise(VWGroundNoiseWorn, place * 0.3125, VWGroundPeriodMetres * 0.3125) +
                          0.22 * source.noise(VWGroundNoiseWornFine, place * 1.75, VWGroundPeriodMetres * 1.75);
    const float worn = metal::smoothstep(0.77, 0.87, patches + 0.5 * bare);
    const float soft = (1.0 - bare) * (1.0 - white);
    return float4(land * soft * worn, bare * (1.0 - white), (1.0 - land) * soft + white, broad);
}

/// Whether what is pale there is snow. Sand only lies far below it.
inline bool lies_in_snow(float height_above_sea) {
    return height_above_sea > 75.0;
}

/// `shares` is from ground_shares().
inline GroundMix ground_mix(float4 shares, float height_above_sea) {
    const bool has_snow = lies_in_snow(height_above_sea);
    const float broad = shares.w;
    return {{VWGroundSand, VWGroundGrass, VWGroundSoil, VWGroundRock, VWGroundSnow},
            {has_snow ? 0.0 : shares.z, metal::saturate(1.0 - shares.x - shares.y - shares.z), shares.x, shares.y,
             has_snow ? shares.z : 0.0},
            {ground_color(VWGroundSand, broad), ground_color(VWGroundGrass, broad), ground_color(VWGroundSoil, broad),
             ground_color(VWGroundRock, broad), ground_color(VWGroundSnow, broad)}};
}

template <typename Noise>
inline GroundMix ground_mix(Noise source, float2 place, float height_above_sea, float upright) {
    return ground_mix(ground_shares(source, place, height_above_sea, upright), height_above_sea);
}

/// For the few places that have no pictures.
inline GroundMix ground_mix(float2 place, float height_above_sea, float upright) {
    return ground_mix(WorkedOutGroundNoise{}, place, height_above_sea, upright);
}
