#pragma once

namespace vw::physics {

/// A touch that overlaps is pushed apart like a strongly damped spring, not at once, so that
/// stacks come to rest. After Catto, Soft Constraints (2011) and Solver2D (2024).
struct Softness {
    /// Speed apart for each metre of overlap.
    float push = 0.0F;
    float keep = 1.0F;
    float forget = 0.0F;

    /// `seconds` of one small step, `hertz` of the spring.
    [[nodiscard]] static constexpr Softness of(float seconds, float hertz, float damping) {
        constexpr float kTwoPi = 6.2831853F;
        const auto omega = kTwoPi * hertz;
        const auto a = 2.0F * damping + seconds * omega;
        const auto b = seconds * omega * a;
        const auto c = 1.0F / (1.0F + b);
        return {omega / a, b * c, c};
    }
};

}  // namespace vw::physics
