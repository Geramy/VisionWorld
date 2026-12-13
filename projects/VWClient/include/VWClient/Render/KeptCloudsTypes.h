#pragma once

// Shared by C++ and Metal, so both sides agree on every byte.

#include <VWClient/Render/ShaderTypes.h>

#include <simd/simd.h>

/// The pictures of how much cloud is where, each for one corner of the noise after another at least twice
/// as close together, so that nothing is lost between them.
enum VWKeptCloudPictures {
    /// All details of the low clouds around the player. It repeats, so that it stays where it is when the
    /// player and the wind move on.
    VWKeptCloudsNear,
    /// The larger details of the low clouds, for the whole pattern.
    VWKeptCloudsFar,
    VWKeptCloudsHigh,
};

enum VWKeptCloudSizes {
    VWNearCloudPoints = 1024,
    VWNearCloudMetres = 8 * VWNearCloudPoints,
    /// From the player along x and z. The rest is what moves in until other pictures are shown, 130 frames later,
    /// also when the player flies.
    VWNearCloudReach = 3400,
    VWFarCloudPoints = 2048,
    VWHighCloudPointsX = 896,
    VWHighCloudPointsZ = 1920,
};

/// So many steps of noise have pictures; see CloudPictures. The finer ones are worked out.
enum VWCloudSteps { VWCloudPictureSteps = 4 };

/// The places of the pass that makes them.
enum VWKeepCloudsTextures { VWKeepCloudsMade = 0, VWKeepCloudsNoise = 1 };

struct VWKeepClouds {
    struct VWClouds clouds;
    simd_float3 sun_direction;
    /// The player in the pattern of the low clouds, in metres.
    simd_float2 middle;
    /// Where the part begins that is made now.
    simd_uint2 first;
    /// How many details; see GraphicsStep.
    int near_steps;
    int far_steps;
    int shade_steps;
    int high_steps;
};
