#pragma once

#include <VWClient/Render/KeptCloudsTypes.h>

#include <metal_stdlib>

/// How much cloud is where, read from the pictures that KeptCloudPictures makes.
struct KeptClouds {
    metal::array<metal::texture2d<float>, VWKeptCloudLayers> pictures [[texture(VWTextureIndexClouds)]];

    /// In red the low clouds at a place in their pattern, in green the clouds between it and the sun.
    /// `is_near` as far as all details are there.
    float2 low(float2 pattern, bool is_near) const {
        constexpr metal::sampler repeating(metal::address::repeat, metal::filter::linear);
        return is_near ? pictures[VWKeptCloudsNear].sample(repeating, pattern / float(VWNearCloudMetres), metal::level(0)).rg
                       : pictures[VWKeptCloudsFar].sample(repeating, pattern / float(VWCloudPeriodMetres), metal::level(0)).rg;
    }

    float high(float2 pattern) const {
        constexpr metal::sampler repeating(metal::address::repeat, metal::filter::linear);
        return pictures[VWKeptCloudsHigh].sample(repeating, pattern / float(VWCloudPeriodMetres), metal::level(0)).r;
    }
};
