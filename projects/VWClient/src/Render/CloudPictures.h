#pragma once

#include <VWClient/Render/ShaderTypes.h>

#include <metal_stdlib>

/// The same noise as repeating_noise(), read from pictures that CloudPictures makes.
struct CloudPictures {
    metal::array<metal::texture2d<float>, VWCloudLayers> numbers [[texture(VWTextureIndexClouds)]];

    /// Detail `step` of a layer of clouds. `cells` is the place in cells of that step.
    float noise(uint layer, int step, float2 cells, float change) const {
        constexpr metal::sampler repeating(metal::address::repeat, metal::filter::linear, metal::mip_filter::nearest);
        // Each step has twice as many cells as the one before, as each level has pixels.
        // The finest ones may be missing; see CloudPictures::update.
        const uint level = numbers[layer].get_num_mip_levels() - 1 - uint(step);
        const float2 size = float2(numbers[layer].get_width(level), numbers[layer].get_height(level));
        const float2 whole = metal::floor(cells);
        const float2 part = cells - whole;
        const float2 place = whole + part * part * (3.0 - 2.0 * part) + 0.5;
        const float2 values = numbers[layer].sample(repeating, place / size, metal::level(float(level))).rg;
        const float passed = metal::fract(change * float(step + 1));
        return metal::mix(values.x, values.y, passed * passed * (3.0 - 2.0 * passed));
    }
};
