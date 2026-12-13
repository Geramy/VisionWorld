#pragma once

#include <VWPhysics/Core/Real3.hpp>
#include <VWPhysics/Core/Symmetric3.hpp>

namespace vw::physics {

/// How a thing moves during one step. It knows no place, only how far it went, so small
/// numbers are exact anywhere. The layout is fixed, so that a graphics chip can use it.
struct alignas(16) BodyMotion {
    Real3 speed;
    float unused_a = 0.0F;
    Real3 spin;
    float unused_b = 0.0F;
    /// Metres since the step began.
    Real3 moved;
    float unused_c = 0.0F;
    /// Radians since the step began, about an axis of that length.
    Real3 turned;
    float unused_d = 0.0F;

    [[nodiscard]] BodyMotion without_minus_zero() const {
        auto clean = *this;
        clean.speed = speed.without_minus_zero();
        clean.spin = spin.without_minus_zero();
        clean.moved = moved.without_minus_zero();
        clean.turned = turned.without_minus_zero();
        return clean;
    }
};
static_assert(sizeof(BodyMotion) == 64);

/// What does not change during a step.
struct alignas(16) BodyMass {
    Symmetric3 ease;
    /// 1 / kilograms, and 0 for what nothing can push.
    float lightness = 0.0F;
    /// 1 for what can be pushed.
    float is_free = 0.0F;
    /// What gravity and forces add in one second.
    Real3 speed_gain;
    float unused_b = 0.0F;
    Real3 spin_gain;
    float unused_c = 0.0F;
};
static_assert(sizeof(BodyMass) == 64);

}  // namespace vw::physics
