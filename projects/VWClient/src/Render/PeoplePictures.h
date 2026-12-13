#pragma once

#include <VWClient/Render/PeopleShaderTypes.h>

#include <metal_stdlib>

struct PersonTextures {
    metal::array<metal::texture2d_array<float>, VWPeoplePictureShelves> shelves
        [[texture(VWTextureIndexPeople)]];
};

constexpr metal::sampler kPicture(metal::filter::linear, metal::mip_filter::linear, metal::max_anisotropy(4));

/// Without single hairs, pores and wrinkles: like a picture of 128 x 128 points. White for none.
static inline float4 blurred(PersonTextures textures, VWPersonPicture picture, float2 uv) {
    if (picture.shelf == VWPeopleNoPicture) {
        return float4(1.0);
    }
    const auto shelf = textures.shelves[picture.shelf];
    const float smaller = metal::max(metal::log2(float(shelf.get_width()) / 128.0), 0.0);
    return shelf.sample(kPicture, uv, picture.layer, metal::level(smaller));
}
