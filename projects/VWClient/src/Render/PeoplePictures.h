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

/// Whether hair, which is cut out of its picture, has nothing here.
static inline bool is_hole(float solid, VWPersonPicture picture, PersonTextures textures, float2 uv) {
    if (picture.shelf != VWPeopleNoPicture) {
        // Smaller pictures blur thin strands away, so further off less is enough.
        solid *= 1.0 + 0.25 * textures.shelves[picture.shelf].calculate_clamped_lod(kPicture, uv);
    }
    return solid < 0.45;
}

/// Leaves out a growing share of the pixels, spread evenly. Below 0 those that stay above 0.
static inline bool is_left_out(float2 pixel, float presence) {
    const float spread = metal::fract(52.9829189 * metal::fract(metal::dot(pixel, float2(0.06711056, 0.00583715))));
    return presence < 0.0 ? -presence > spread : presence <= spread;
}
