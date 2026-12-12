#pragma once

#include <VWClient/Render/ShaderTypes.h>

#include <metal_stdlib>

/// The same noise as repeating_noise(), read from pictures that CloudPictures makes.
struct CloudPictures {
    metal::array<metal::texture2d<float>, VWCloudPictures> numbers [[texture(VWTextureIndexClouds)]];

    /// Detail `step` of a layer of clouds. `cells` is the place in cells of that step.
    float noise(uint layer, int step, float2 cells, float change) const {
        constexpr metal::sampler repeating(metal::address::repeat, metal::filter::linear);
        const auto picture = numbers[(layer == 0 ? 0 : int(VWLowCloudSteps)) + step];
        const float2 whole = metal::floor(cells);
        const float2 part = cells - whole;
        const float2 place = whole + part * part * (3.0 - 2.0 * part) + 0.5;
        const float2 values = picture.sample(repeating, place / float2(picture.get_width(), picture.get_height())).rg;
        const float passed = metal::fract(change * float(step + 1));
        return metal::mix(values.x, values.y, passed * passed * (3.0 - 2.0 * passed));
    }
};
