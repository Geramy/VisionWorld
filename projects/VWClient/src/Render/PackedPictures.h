#pragma once

#include <VWClient/Render/MaterialShaderTypes.h>

#include "PeoplePictures.h"

/// Reads a picture that may share its layer with others. `uv` is 0 to 1 in the picture, and
/// `across` and `down` are its changes to the next pixels. White for none.
static inline float4 packed(PersonTextures textures, VWPicturePlace place, float2 uv, float2 across, float2 down) {
    if (place.shelf == VWPeopleNoPicture) {
        return float4(1.0);
    }
    constexpr metal::sampler repeating(metal::filter::linear, metal::mip_filter::linear, metal::address::repeat,
                                       metal::max_anisotropy(4));
    const auto shelf = textures.shelves[place.shelf];
    if (place.size[0] == 65535 && place.size[1] == 65535) {
        return shelf.sample(repeating, uv, place.layer, metal::gradient2d(across, down));
    }
    const float2 size = float2(place.size[0], place.size[1]) / 65535.0;
    const float2 corner = float2(place.corner[0], place.corner[1]) / 65535.0;
    // A pixel that covers more would also show the neighbours. The edge around a picture is 1/30
    // of it, and 1.6 times that lets 1.2 % through at most: measured, see docs/Drawing.md.
    const float most = metal::min(size.x, size.y) * (1.6 / 30.0);
    const float2 one = across * size;
    const float2 other = down * size;
    return shelf.sample(kPicture, corner + metal::saturate(uv) * size, place.layer,
                        metal::gradient2d(one * metal::min(1.0, most / metal::max(metal::length(one), 1e-9)),
                                          other * metal::min(1.0, most / metal::max(metal::length(other), 1e-9))));
}
