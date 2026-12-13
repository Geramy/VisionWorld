#pragma once

#include <VWVoice/Codec/Sound.hpp>

#include <cmath>
#include <cstddef>
#include <numbers>
#include <span>
#include <vector>

namespace vw::voice {

/// Made-up sounds for tests.
struct Voice {
    /// Like a spoken vowel: a tone with overtones that swells and fades like syllables.
    [[nodiscard]] static std::vector<float> speech(double seconds, double pitch_hz = 140.0) {
        std::vector<float> sound(static_cast<std::size_t>(seconds * kSampleRate));
        for (std::size_t i = 0; i < sound.size(); ++i) {
            const auto time = static_cast<double>(i) / kSampleRate;
            const auto angle = 2.0 * std::numbers::pi * pitch_hz * time;
            double sample = 0.0;
            for (int overtone = 1; overtone <= 12; ++overtone) {
                sample += std::sin(angle * overtone) / overtone;
            }
            const auto syllable = 0.6 + 0.4 * std::sin(2.0 * std::numbers::pi * 4.0 * time);
            sound[i] = static_cast<float>(0.15 * sample * syllable);
        }
        return sound;
    }

    [[nodiscard]] static std::vector<float> silence(double seconds) {
        return std::vector<float>(static_cast<std::size_t>(seconds * kSampleRate));
    }

    [[nodiscard]] static float loudness(std::span<const float> sound) {
        double sum = 0.0;
        for (const auto sample : sound) {
            sum += static_cast<double>(sample) * sample;
        }
        return static_cast<float>(std::sqrt(sum / static_cast<double>(sound.size())));
    }

    /// How much of a tone is in the sound, about 1 for a full tone of that height.
    [[nodiscard]] static float tone(std::span<const float> sound, double hz) {
        double real = 0.0;
        double imaginary = 0.0;
        for (std::size_t i = 0; i < sound.size(); ++i) {
            const auto angle = 2.0 * std::numbers::pi * hz * static_cast<double>(i) / kSampleRate;
            real += sound[i] * std::cos(angle);
            imaginary += sound[i] * std::sin(angle);
        }
        return static_cast<float>(2.0 * std::hypot(real, imaginary) /
                                  static_cast<double>(sound.size()));
    }
};

}  // namespace vw::voice
