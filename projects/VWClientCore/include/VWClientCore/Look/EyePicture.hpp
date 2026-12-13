#pragma once

#include <cmath>

namespace vw::client {

/// Where the irises are in the picture of the eyes, which all people have laid out alike.
/// PersonDye.h knows the same.
struct EyePicture {
    /// Clear of the pupil and of the dark edge. `u` and `v` go from 0 to 1.
    static bool is_iris(float u, float v) {
        const auto is_around = [&](float x, float y) {
            const auto away = std::hypot(u - x, v - y);
            return away > 0.045F && away < 0.105F;
        };
        return is_around(0.6975F, 0.285F) || is_around(0.27F, 0.6975F);
    }
};

}  // namespace vw::client
