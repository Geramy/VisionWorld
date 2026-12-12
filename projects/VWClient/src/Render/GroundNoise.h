#pragma once

#include <VWClient/Render/ShaderTypes.h>

#include "Noise.h"

/// The noises of the ground, worked out in every pixel. `cells` is the place in cells of
/// the noise, which repeats after `period` of them.
struct WorkedOutGroundNoise {
    float noise(VWGroundNoise, float2 cells, float period) const { return repeating_noise(cells, period); }
};

/// The same numbers, read from the pictures that GroundNoise makes.
struct GroundNoisePictures {
    metal::array<metal::texture2d<float>, VWGroundNoises> numbers [[texture(VWTextureIndexGroundNoise)]];

    float noise(VWGroundNoise which, float2 cells, float period) const {
        constexpr metal::sampler repeating(metal::address::repeat, metal::filter::nearest);
        const float2 cell = metal::floor(cells);
        const float2 t = metal::smoothstep(0.0, 1.0, cells - cell);
        // Between four cells, so that none of them is missed by rounding.
        const float4 corners = numbers[which].gather(repeating, (cell + 1.0) / period);
        return metal::mix(metal::mix(corners.w, corners.z, t.x), metal::mix(corners.x, corners.y, t.x), t.y);
    }
};
