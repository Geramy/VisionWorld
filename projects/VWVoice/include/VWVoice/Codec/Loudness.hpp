#pragma once

#include <algorithm>
#include <cmath>
#include <span>

namespace vw::voice {

/// From 0 to 1; speech close by is at about 0.1.
[[nodiscard]] inline float loudness_of(std::span<const float> sound) {
    float sum = 0.0F;
    for (const auto sample : sound) {
        sum += sample * sample;
    }
    return sound.empty() ? 0.0F : std::sqrt(sum / static_cast<float>(sound.size()));
}

/// How far a sign that shows this rises, from 0 to 1, so that quiet speech is seen too.
[[nodiscard]] inline float shown_level(float loudness) {
    return std::min(1.6F * std::sqrt(loudness), 1.0F);
}

}  // namespace vw::voice
