#pragma once

#include <VWClient/Render/ShaderTypes.h>

#include <metal_stdlib>

#include "Atmosphere.h"
#include "CloudNoise.h"
#include "KeptClouds.h"

// The shared sky. What is at a place in the world depends only on that place and
// on the weather, never on who looks.


/// The low clouds are in heaps, the high ones in long thin streaks.
constant float kLowCloudMetres = 1300.0;
constant float kHighCloudMetres = 5200.0;
/// So far towards the sun lies what casts shade on a low cloud.
constant float kCloudShadeMetres = 170.0;

inline uint2 cells_of(uint layer) {
    return layer == 0 ? uint2(VWLowCloudCellsX, VWLowCloudCellsZ) : uint2(VWHighCloudCellsX, VWHighCloudCellsZ);
}

/// The noise of the clouds without CloudNumbers, for a few points such as corners of the land.
struct WorkedOutNoise {
    uint seed;

    float noise(uint layer, int step, float2 cells, float change) const {
        const uint pace = uint(step) + 1;
        return repeating_noise(float3(cells, change * float(pace)),
                               uint3(cells_of(layer) << uint(step), uint(VWCloudChangePeriod) * pace),
                               seed + layer * 31 + uint(step));
    }
};

/// How much cloud is at a place in the pattern of its layer, from 0 to 1. Finer detail comes and goes
/// faster, as it does in real clouds.
template <typename Noise>
inline float cloud_at(float2 pattern, float change, Noise noise, uint layer, float clear, int detail) {
    // Adding a whole period keeps every number above zero.
    const float2 wrapped = pattern / float(VWCloudPeriodMetres) + 2.0;
    float sum = 0.0;
    float strength = 0.5;
    for (int i = 0; i < detail; ++i) {
        sum += strength * noise.noise(layer, i, wrapped * float2(cells_of(layer) << uint(i)), change);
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

inline float high_edge_of(float cover) {
    return edge_of(cover * 0.8);
}

/// Where the way from a place on the land to the sun goes through the low clouds, in their pattern.
inline float2 below_clouds(float3 world, float3 sun, constant VWClouds& clouds) {
    return world.xz + sun.xz / sun.y * (kLowCloudMetres - world.y) + clouds.pattern[0];
}

/// So much of the sun comes through as much cloud.
inline float sunlight_through(float cloud) {
    return 1.0 - 0.75 * cloud;
}

/// How much of the sun reaches a place on the land, from 0 to 1.
inline float sunlight_at(float3 world, float3 sun, constant VWClouds& clouds) {
    if (clouds.cover <= 0.0) {
        return 1.0;
    }
    return sunlight_through(cloud_at(below_clouds(world, sun, clouds), clouds.change, WorkedOutNoise{clouds.seed}, 0,
                                     edge_of(clouds.cover), 3));
}

/// The same from the kept pictures, for pixels. `place` is from below_clouds().
inline float sunlight_below(float2 place, constant VWClouds& clouds, KeptClouds kept) {
    return clouds.cover <= 0.0 ? 1.0 : sunlight_through(kept.low(place, false).x);
}

/// The sky from a place in the world, in a direction.
inline float3 cloudy_sky(float3 from, float3 direction, constant VWSceneUniforms& scene, KeptClouds kept) {
    const float3 sun = scene.sun_direction;
    constant VWClouds& clouds = scene.clouds;
    float3 color = sky_color(direction, sun);
    if (direction.y <= 0.03 || clouds.cover <= 0.0) {
        return color;
    }
    const float facing = metal::saturate(metal::dot(direction, sun));

    // Distant clouds melt into the haze before they get too small.
    const float high_metres = (kHighCloudMetres - from.y) / direction.y;
    const float high_shown = metal::smoothstep(0.06, 0.30, direction.y) * 0.45;
    if (high_shown > 0.0) {
        const float streaks = kept.high(from.xz + direction.xz * high_metres + clouds.pattern[1]);
        color = metal::mix(color, float3(0.93, 0.95, 0.98) + float3(1.0, 0.85, 0.6) * metal::pow(facing, 24.0) * 0.4,
                           streaks * high_shown);
    }

    const float low_metres = (kLowCloudMetres - from.y) / direction.y;
    const float2 place = from.xz + direction.xz * low_metres;
    const float shown = metal::smoothstep(0.03, 0.16, direction.y);
    const bool is_near = low_metres < 4000.0 && metal::all(metal::abs(place - scene.middle_eye.xz) < float(VWNearCloudReach));
    const float2 low = kept.low(place + clouds.pattern[0], is_near);
    const float thickness = low.x;
    if (thickness <= 0.0) {
        return color;
    }
    // Cloud between here and the sun casts shade on this part.
    const float light = metal::exp(-0.8 * low.y - 0.35 * thickness);
    const float3 cloud = metal::mix(float3(0.50, 0.57, 0.67), float3(1.0, 0.97, 0.92), light) +
                         float3(1.0, 0.85, 0.6) * metal::pow(facing, 16.0) * 0.35 * light;
    return metal::mix(color, cloud, shown * thickness * 0.94);
}
