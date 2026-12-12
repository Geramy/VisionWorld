#pragma once

namespace vw::client {

enum class WalkingSpeed { Slow, Normal, Fast };

/// How fast someone of life size goes, in metres a second. Moving faster than people
/// walk, with a body that stands still, makes many feel sick.
struct Pace {
    float walk = 1.4F;
    float run = 1.4F;

    [[nodiscard]] static constexpr Pace of(WalkingSpeed speed, bool may_run) {
        constexpr float kRunFactor = 2.0F;
        const auto walk = speed == WalkingSpeed::Slow     ? 0.8F
                          : speed == WalkingSpeed::Normal ? 1.4F
                                                          : 2.2F;
        return {walk, may_run ? walk * kRunFactor : walk};
    }
};

}  // namespace vw::client
