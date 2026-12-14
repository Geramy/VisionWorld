#include <VWPhysics/Flight/Rotorcraft.hpp>

#include <algorithm>
#include <cmath>

namespace vw::physics {
namespace {

[[nodiscard]] float clean_clamp(float value, float lo, float hi) {
    if (!std::isfinite(value)) {
        return 0.0F;
    }
    return std::clamp(value, lo, hi);
}

[[nodiscard]] float clean_non_negative(float value) {
    return (std::isfinite(value) && value > 0.0F) ? value : 0.0F;
}

}  // namespace

RotorMake RotorMake::light_helicopter() { return RotorMake{}; }

Rotorcraft::Rotorcraft(const BodyView& body, const RotorMake& make, const RotorControls& controls,
                       const Real3& planet_up)
    : body_(body),
      make_(make),
      controls_{.collective = clean_clamp(controls.collective, 0.0F, 1.0F),
                .pitch = clean_clamp(controls.pitch, -1.0F, 1.0F),
                .roll = clean_clamp(controls.roll, -1.0F, 1.0F),
                .yaw = clean_clamp(controls.yaw, -1.0F, 1.0F)},
      planet_up_(planet_up.length() > 1e-4F ? planet_up.normalized() : Real3{0.0F, 1.0F, 0.0F}) {}

Push Rotorcraft::push() const {
    const Real3 body_up = body_.turn.apply({0.0F, 1.0F, 0.0F});
    const Real3 body_right = body_.turn.apply({1.0F, 0.0F, 0.0F});
    const Real3 body_ahead = body_.turn.apply({0.0F, 0.0F, -1.0F});

    const float thrust = controls_.collective * clean_non_negative(make_.max_thrust);
    const float speed_mag = body_.speed.length();
    const float drag_coeff = clean_non_negative(make_.linear_drag) +
                             clean_non_negative(make_.quadratic_drag) * speed_mag;

    Push result{};
    result.force = body_up * thrust - body_.speed * drag_coeff;

    // Right-handed local axes (+X right, +Y up, -Z ahead):
    // -body_right pitches nose down; +body_ahead banks right; -body_up yaws right.
    result.torque = body_right * (-controls_.pitch * clean_non_negative(make_.pitch_torque)) +
                    body_ahead * (controls_.roll * clean_non_negative(make_.roll_torque)) +
                    body_up * (-controls_.yaw * clean_non_negative(make_.yaw_torque));

    // Only apply gentle self-righting while upright so an inverted craft does not stall.
    const float upright = body_up.dot(planet_up_);
    if (upright > 0.0F) {
        result.torque += body_up.cross(planet_up_) * clean_non_negative(make_.auto_level);
    }

    result.torque -= body_.spin * clean_non_negative(make_.angular_damping);
    return result;
}

}  // namespace vw::physics
