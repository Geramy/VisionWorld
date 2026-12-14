#pragma once

#include <VWPhysics/Bodies/BodyView.hpp>
#include <VWPhysics/Registry/IForce.hpp>

namespace vw::physics {

/// Physical parameters of a rotorcraft (helicopter). Rotorcraft face -z, with +x right and +y up.
struct RotorMake {
    /// Maximum main-rotor lift along body +y, in newtons.
    float max_thrust = 18'000.0F;
    /// Cyclic pitch torque about local -x (nose down), in newton-metres.
    float pitch_torque = 3'500.0F;
    /// Cyclic roll torque about local -z (bank right), in newton-metres.
    float roll_torque = 3'000.0F;
    /// Anti-torque / tail-rotor yaw torque about local -y (turn right), in newton-metres.
    float yaw_torque = 2'500.0F;
    /// Linear air drag, in N / (m/s).
    float linear_drag = 120.0F;
    /// Quadratic air drag, in N / (m/s)^2.
    float quadratic_drag = 1.2F;
    /// Rotational damping in air, in N·m / (rad/s).
    float angular_damping = 1'800.0F;
    /// Gentle self-righting torque toward `planet_up`, in N·m.
    float auto_level = 600.0F;

    /// A light two-seat helicopter (~900–1200 kg).
    [[nodiscard]] static RotorMake light_helicopter();
};

/// Pilot control inputs, typically driven by hand-operated collective and cyclic joints.
struct RotorControls {
    /// Main rotor collective pitch: 0 (idle) to 1 (full climb power).
    float collective = 0.0F;
    /// Cyclic forward/back: -1 (nose up / back) to +1 (nose down / forward).
    float pitch = 0.0F;
    /// Cyclic left/right: -1 (bank left) to +1 (bank right).
    float roll = 0.0F;
    /// Tail rotor pedals: -1 (yaw left) to +1 (yaw right).
    float yaw = 0.0F;
};

/// Computes aerodynamic lift, drag, cyclic/yaw torques, and stabilization for a rotorcraft body.
class Rotorcraft {
public:
    Rotorcraft(const BodyView& body, const RotorMake& make, const RotorControls& controls,
               const Real3& planet_up);

    [[nodiscard]] Push push() const;

private:
    const BodyView& body_;
    const RotorMake& make_;
    RotorControls controls_;
    Real3 planet_up_;
};

}  // namespace vw::physics
