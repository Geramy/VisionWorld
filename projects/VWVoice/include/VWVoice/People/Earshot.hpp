#pragma once

#include <algorithm>

namespace vw::voice {

/// How voices fade with distance, in metres for people of life size.
class Earshot {
public:
    /// As far as those nearby read what somebody writes.
    static constexpr float kFarthest = 25.0F;

    /// What to multiply a voice with, from 0 to 1. As in the open air it halves when the
    /// distance doubles, and it is gone at kFarthest without a step.
    [[nodiscard]] static constexpr float gain(float metres) {
        const auto open_air = kFullVoice / std::max(metres, kFullVoice);
        const auto end = std::clamp((kFarthest - metres) / (kFarthest - kFadesFrom), 0.0F, 1.0F);
        return open_air * end;
    }

private:
    /// Two people who talk to each other stand about this far apart.
    static constexpr float kFullVoice = 1.5F;
    static constexpr float kFadesFrom = 15.0F;
};

}  // namespace vw::voice
