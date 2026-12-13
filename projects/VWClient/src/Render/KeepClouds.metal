#include <VWClient/Render/KeptCloudsTypes.h>

#include "CloudNumbers.h"
#include "Clouds.h"

using namespace metal;

/// The point of a picture that the thread makes.
static uint2 point_of(uint2 cell, constant VWKeepClouds& keep) {
    return cell * keep.square + keep.first;
}

struct CloudNoise {
    CloudNumbers numbers;
    WorkedOutNoise worked_out;

    float noise(uint layer, int step, float2 cells, float change) const {
        return step < VWCloudPictureSteps ? numbers.noise(layer, step, cells, change)
                                          : worked_out.noise(layer, step, cells, change);
    }
};

/// The low clouds at a place in their pattern, and the clouds between it and the sun.
static float4 low_clouds(float2 pattern, constant VWKeepClouds& keep, CloudNoise noise, int steps) {
    const float clear = edge_of(keep.clouds.cover);
    const float2 to_sun = normalize(keep.sun_direction.xz) * kCloudShadeMetres;
    return float4(cloud_at(pattern, keep.clouds.change, noise, 0, clear, steps),
                  cloud_at(pattern + to_sun, keep.clouds.change, noise, 0, clear, keep.shade_steps), 0.0, 0.0);
}

// See KeptCloudPictures. Threads outside of the picture write nothing.

kernel void keep_near_clouds(texture2d<float, access::write> made [[texture(VWKeepCloudsMade)]], CloudNumbers numbers,
                             constant VWKeepClouds& keep [[buffer(0)]], uint2 cell [[thread_position_in_grid]]) {
    const uint2 at = point_of(cell, keep);
    if (any(at >= uint2(VWNearCloudPoints))) {
        return;
    }
    // The picture repeats. Of all places that the point stands for, the one nearest to the player counts.
    const float wide = float(VWNearCloudMetres);
    const float2 first = (float2(at) + 0.5) * (wide / float(VWNearCloudPoints));
    const float2 pattern = first + wide * round((keep.middle - first) / wide);
    made.write(low_clouds(pattern, keep, {numbers, {keep.clouds.seed}}, keep.near_steps), at);
}

kernel void keep_far_clouds(texture2d<float, access::write> made [[texture(VWKeepCloudsMade)]], CloudNumbers numbers,
                            constant VWKeepClouds& keep [[buffer(0)]], uint2 cell [[thread_position_in_grid]]) {
    const uint2 at = point_of(cell, keep);
    if (any(at >= uint2(VWFarCloudPoints))) {
        return;
    }
    const float2 pattern = (float2(at) + 0.5) * (float(VWCloudPeriodMetres) / float(VWFarCloudPoints));
    made.write(low_clouds(pattern, keep, {numbers, {keep.clouds.seed}}, keep.far_steps), at);
}

kernel void keep_high_clouds(texture2d<float, access::write> made [[texture(VWKeepCloudsMade)]], CloudNumbers numbers,
                             constant VWKeepClouds& keep [[buffer(0)]], uint2 cell [[thread_position_in_grid]]) {
    const uint2 at = point_of(cell, keep);
    const uint2 points = uint2(VWHighCloudPointsX, VWHighCloudPointsZ);
    if (any(at >= points)) {
        return;
    }
    const float2 pattern = (float2(at) + 0.5) * (float(VWCloudPeriodMetres) / float2(points));
    const CloudNoise noise{numbers, {keep.clouds.seed}};
    made.write(float4(cloud_at(pattern, keep.clouds.change, noise, 1, high_edge_of(keep.clouds.cover), keep.high_steps)), at);
}
