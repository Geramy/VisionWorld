#pragma once

namespace vw::client {

enum class WalkingSpeed { Slow, Normal, Fast };

/// How fast someone of life size goes, in metres a second. Moving faster than people
/// walk, with a body that stands still, makes many feel sick.
struct Pace {
    static constexpr float kNormalWalk = 1.8F;

    float walk = kNormalWalk;
    float run = kNormalWalk;

    [[nodiscard]] static constexpr Pace of(WalkingSpeed speed, bool may_run) {
        constexpr float kRunFactor = 2.0F;
        const auto walk = speed == WalkingSpeed::Slow     ? 1.0F
                          : speed == WalkingSpeed::Normal ? kNormalWalk
                                                          : 2.6F;
        return {walk, may_run ? walk * kRunFactor : walk};
    }
};

}  // namespace vw::client
