#pragma once

#include <VWClient/Render/ShaderTypes.h>

#include <metal_stdlib>

#include "Atmosphere.h"
#include "CloudNoise.h"
#include "CloudPictures.h"

// The shared sky. What is at a place in the world depends only on that place and
// on the weather, never on who looks.


/// The low clouds are in heaps, the high ones in long thin streaks.
constant float kLowCloudMetres = 1300.0;
constant float kHighCloudMetres = 5200.0;

inline uint2 cells_of(uint layer) {
    return layer == 0 ? uint2(VWLowCloudCellsX, VWLowCloudCellsZ) : uint2(VWHighCloudCellsX, VWHighCloudCellsZ);
}

/// The noise of the clouds without CloudPictures, for a few points such as corners of the land.
struct WorkedOutNoise {
    uint seed;

    float noise(uint layer, int step, float2 cells, float change) const {
        const uint pace = uint(step) + 1;
        return repeating_noise(float3(cells, change * float(pace)),
                               uint3(cells_of(layer) << uint(step), uint(VWCloudChangePeriod) * pace),
                               seed + layer * 31 + uint(step));
    }
};

/// How much cloud is above a place, from 0 to 1. `place` is in metres on the layer.
/// Finer detail comes and goes faster, as it does in real clouds.
template <typename Noise>
inline float cloud_at(float2 place, constant VWClouds& clouds, Noise noise, uint layer, float clear, int detail) {
    const float2 pattern = place + clouds.pattern[layer];
    // Adding a whole period keeps every number above zero.
    const float2 wrapped = pattern / float(VWCloudPeriodMetres) + 2.0;
    float sum = 0.0;
    float strength = 0.5;
    for (int i = 0; i < detail; ++i) {
        sum += strength * noise.noise(layer, i, wrapped * float2(cells_of(layer) << uint(i)), clouds.change);
        strength *= 0.5;
    }
    // Detail left out counts as average, so clouds keep their size.
    sum += strength * 0.97;
    return metal::smoothstep(clear, clear + 0.17, sum);
}

/// The value of the noise at which clouds begin.
inline float edge_of(float cover) {
    return metal::mix(0.78, 0.22, cover);
}

template <typename Noise>
inline float low_cloud_at(float2 place, constant VWClouds& clouds, Noise noise, int detail) {
    return cloud_at(place, clouds, noise, 0, edge_of(clouds.cover), detail);
}

/// How much of the sun reaches a place on the land, from 0 to 1.
inline float sunlight_at(float3 world, float3 sun, constant VWClouds& clouds) {
    if (clouds.cover <= 0.0) {
        return 1.0;
    }
    const float2 above = world.xz + sun.xz / sun.y * (kLowCloudMetres - world.y);
    return 1.0 - 0.75 * low_cloud_at(above, clouds, WorkedOutNoise{clouds.seed}, 3);
}

/// How many steps of detail each part of the clouds has; see GraphicsStep. Usual has those that
/// there are pictures of.
struct PlainClouds {
    static constant int near = 4, far = 3, high = 3, shade = 2;
};
struct UsualClouds {
    static constant int near = VWLowCloudSteps, far = 4, high = VWHighCloudSteps, shade = 3;
};

/// The sky from a place in the world, in a direction.
template <typename Detail>
inline float3 cloudy_sky(float3 from, float3 direction, float3 sun, constant VWClouds& clouds,
                         CloudPictures pictures) {
    float3 color = sky_color(direction, sun);
    const bool is_clear = clouds.cover <= 0.0;
    if (direction.y <= 0.03 || is_clear) {
        return color;
    }
    const float facing = metal::saturate(metal::dot(direction, sun));

    // Distant clouds melt into the haze before they get too small.
    const float high_metres = (kHighCloudMetres - from.y) / direction.y;
    const float high_shown = metal::smoothstep(0.06, 0.30, direction.y) * 0.45;
    if (high_shown > 0.0) {
        const float streaks = cloud_at(from.xz + direction.xz * high_metres, clouds, pictures, 1,
                                       edge_of(clouds.cover * 0.8), Detail::high);
        color = metal::mix(color, float3(0.93, 0.95, 0.98) + float3(1.0, 0.85, 0.6) * metal::pow(facing, 24.0) * 0.4,
                           streaks * high_shown);
    }

    const float low_metres = (kLowCloudMetres - from.y) / direction.y;
    const float2 place = from.xz + direction.xz * low_metres;
    const float shown = metal::smoothstep(0.03, 0.16, direction.y);
    const float thickness = low_cloud_at(place, clouds, pictures, low_metres < 4000.0 ? Detail::near : Detail::far);
    if (thickness <= 0.0) {
        return color;
    }
    // Cloud between here and the sun casts shade on this part.
    const float shade = low_cloud_at(place + metal::normalize(sun.xz) * 170.0, clouds, pictures, Detail::shade);
    const float light = metal::exp(-0.8 * shade - 0.35 * thickness);
    const float3 cloud = metal::mix(float3(0.50, 0.57, 0.67), float3(1.0, 0.97, 0.92), light) +
                         float3(1.0, 0.85, 0.6) * metal::pow(facing, 16.0) * 0.35 * light;
    return metal::mix(color, cloud, shown * thickness * 0.94);
}
