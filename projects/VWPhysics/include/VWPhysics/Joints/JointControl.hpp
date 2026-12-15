#pragma once

#include <VWPhysics/Bodies/Body.hpp>
#include <VWPhysics/Core/Real3.hpp>
#include <VWPhysics/Core/Turn.hpp>
#include <VWShared/Globe/Place.hpp>

#include <cstdint>

namespace vw::physics {

/// What sort of physical motion a constrained hand control allows.
enum class JointKind : std::uint8_t {
    /// Pivots around local +X (e.g., helicopter collective lever or switch).
    Hinge = 0,
    /// Pivots around local +X (pitch) and +Z (roll) within limits (e.g., cyclic stick).
    Gimbal = 1,
    /// Slides along local -Z (forward/back) within metre stops (e.g., throttle rail).
    Slider = 2,
};

/// Physical limits and spring/damping response of a hand-operated control.
struct JointLimits {
    JointKind kind = JointKind::Hinge;
    /// Mount point in the parent body's local frame (metres).
    Real3 anchor_offset{};
    /// Length from pivot to grip along local +Y for Hinge/Gimbal (metres).
    float handle_length = 0.35F;
    /// Primary axis limits: radians for Hinge/Gimbal pitch, metres for Slider.
    float min_a = -0.5F;
    float max_a = 0.5F;
    /// Secondary axis limits: radians for Gimbal roll (unused by Hinge/Slider).
    float min_b = -0.5F;
    float max_b = 0.5F;
    /// Neutral resting position returned to when return_spring > 0.
    float rest_a = 0.0F;
    float rest_b = 0.0F;
    /// Spring stiffness pulling back toward rest (0 = friction hold, stays where left).
    float return_spring = 0.0F;
    /// Velocity damping (1/s). Higher values feel heavier / more damped.
    float damping = 8.0F;
    /// When true on a Gimbal, clamps (a, b) inside the ellipse defined by max extents.
    bool circular_limit = false;
};

/// A constrained physical hand control (lever, cyclic stick, or slider) mounted to a parent
/// Stand (such as a helicopter cockpit or fixed console). Hands pull the handle, and the
/// joint enforces physical stops, damping, and optional return-to-center spring forces.
class JointControl {
public:
    explicit JointControl(JointLimits limits = {});

    [[nodiscard]] const JointLimits& limits() const { return limits_; }
    void set_limits(JointLimits limits);

    /// Drives the control directly to a clamped position (e.g. script preset or reset).
    void set_values(float a, float b = 0.0F);

    /// Steps the control while a player's hand is pulling its handle toward `hand_place`.
    void step_hand(const Stand& parent, const globe::Place& hand_place, float step_seconds);

    /// Steps the control when released (returns to rest if spring > 0, else damps to a stop).
    void step_free(float step_seconds);

    /// Current primary/secondary values (radians for Hinge/Gimbal, metres for Slider).
    [[nodiscard]] float value_a() const { return value_a_; }
    [[nodiscard]] float value_b() const { return value_b_; }
    [[nodiscard]] float speed_a() const { return speed_a_; }
    [[nodiscard]] float speed_b() const { return speed_b_; }

    /// Current values mapped to [0, 1] across [min, max].
    [[nodiscard]] float unit_a() const;
    [[nodiscard]] float unit_b() const;

    /// Current values mapped to [-1, 1] across [min, max].
    [[nodiscard]] float normalized_a() const;
    [[nodiscard]] float normalized_b() const;

    /// Exact world pose of the gripped handle, following `parent` and constrained by limits.
    [[nodiscard]] Stand handle_stand(const Stand& parent) const;

private:
    static void clamp_axis(float& value, float& speed, float min_v, float max_v);
    void clamp_state();
    static void step_axis(float& value, float& speed, float target, float stiffness, float damping,
                          float dt, float min_v, float max_v);

    JointLimits limits_;
    float value_a_ = 0.0F;
    float value_b_ = 0.0F;
    float speed_a_ = 0.0F;
    float speed_b_ = 0.0F;
};

}  // namespace vw::physics
