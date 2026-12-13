#pragma once

#include <VWVoice/Codec/Sound.hpp>

#include <cmath>
#include <cstddef>
#include <numbers>
#include <vector>

namespace vw::voice {

/// The soft sound with which the microphone goes on, two notes upwards, or off, the same
/// two downwards.
struct Chime {
    [[nodiscard]] static std::vector<float> make(bool rises) {
        constexpr double kSeconds = 0.09;
        constexpr double kLow = 523.25;
        constexpr double kHigh = 783.99;
        constexpr double kLoudness = 0.06;
        constexpr auto kNote = static_cast<std::size_t>(kSeconds * kSampleRate);
        std::vector<float> sound;
        sound.reserve(2 * kNote);
        for (const auto hz : {rises ? kLow : kHigh, rises ? kHigh : kLow}) {
            for (std::size_t i = 0; i < kNote; ++i) {
                const auto at = static_cast<double>(i) / static_cast<double>(kNote);
                // Swells and fades within the note, so that nothing clicks.
                const auto swell = std::pow(std::sin(std::numbers::pi * at), 2.0);
                sound.push_back(static_cast<float>(
                    kLoudness * swell *
                    std::sin(2.0 * std::numbers::pi * hz * kSeconds * at)));
            }
        }
        return sound;
    }
};

}  // namespace vw::voice
