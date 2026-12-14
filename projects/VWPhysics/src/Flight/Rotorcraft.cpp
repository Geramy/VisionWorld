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
    const float raw_drag = clean_non_negative(make_.linear_drag) +
                           clean_non_negative(make_.quadratic_drag) * speed_mag;
    // Cap linear drag so a single 30 Hz step cannot reverse velocity for any body mass.
    const float max_drag = std::max(body_.kilograms, 0.1F) * 12.0F;
    const float drag_coeff = std::min(raw_drag, max_drag);

    Push result{};
    result.force = body_up * thrust - body_.speed * drag_coeff;

    // Right-handed local axes (+X right, +Y up, -Z ahead):
    // -body_right pitches nose down; +body_ahead banks right; -body_up yaws right.
    const float pitch_t = clean_non_negative(make_.pitch_torque);
    const float roll_t = clean_non_negative(make_.roll_torque);
    const float yaw_t = clean_non_negative(make_.yaw_torque);
    result.torque = body_right * (-controls_.pitch * pitch_t) +
                    body_ahead * (controls_.roll * roll_t) +
                    body_up * (-controls_.yaw * yaw_t);

    // Only apply gentle self-righting while upright so an inverted craft does not stall.
    const float upright = body_up.dot(planet_up_);
    if (upright > 0.0F) {
        const float level_cap = std::max(pitch_t, roll_t);
        const float level = std::min(clean_non_negative(make_.auto_level), level_cap);
        result.torque += body_up.cross(planet_up_) * level;
    }

    // Cap angular damping relative to approximate inertia (0.2 * m * r^2) for unconditional stability.
    const float reach = std::max(body_.shape.reach, 0.05F);
    const float approx_inertia = 0.2F * std::max(body_.kilograms, 0.1F) * reach * reach;
    const float ang_damp = std::min(clean_non_negative(make_.angular_damping), approx_inertia * 8.0F);
    result.torque -= body_.spin * ang_damp;
    return result;
}

}  // namespace vw::physics
