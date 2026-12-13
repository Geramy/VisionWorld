#pragma once

#include <array>
#include <chrono>
#include <cstddef>

namespace vw::voice {

/// Voices are one channel of floating point samples between -1 and 1.
inline constexpr std::size_t kSampleRate = 48'000;
/// What one packet holds.
inline constexpr std::chrono::milliseconds kStep{20};
inline constexpr std::size_t kStepSamples =
    kSampleRate * static_cast<std::size_t>(kStep.count()) / 1'000;

using StepSound = std::array<float, kStepSamples>;

}  // namespace vw::voice
