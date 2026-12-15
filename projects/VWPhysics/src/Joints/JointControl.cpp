#include <VWPhysics/Joints/JointControl.hpp>

#include <VWPhysics/Core/Moving.hpp>

#include <algorithm>
#include <cmath>

namespace vw::physics {
namespace {

constexpr float kMaxStepSeconds = 0.1F;
constexpr float kHandTrackingStiffness = 180.0F;
constexpr float kHandTrackingDamping = 24.0F;
constexpr float kMinVectorLen = 1e-4F;
constexpr float kMinSpan = 1e-6F;

[[nodiscard]] float sanitize(float value, float fallback) {
    return std::isfinite(value) ? value : fallback;
}

[[nodiscard]] Turn axis_turn(const Real3& unit_axis, float radians) {
    const float half = radians * 0.5F;
    const float s = std::sin(half);
    return Turn{unit_axis.x * s, unit_axis.y * s, unit_axis.z * s, std::cos(half)}.normalized();
}

[[nodiscard]] float to_unit(float value, float min_v, float max_v) {
    const float span = max_v - min_v;
    if (span <= kMinSpan) {
        return 0.0F;
    }
    return std::clamp((value - min_v) / span, 0.0F, 1.0F);
}

}  // namespace

JointControl::JointControl(JointLimits limits) {
    set_limits(limits);
    value_a_ = limits_.rest_a;
    value_b_ = limits_.rest_b;
    clamp_state();
}

void JointControl::set_limits(JointLimits limits) {
    limits.handle_length = std::max(sanitize(limits.handle_length, 0.35F), 0.01F);
    limits.min_a = sanitize(limits.min_a, -0.5F);
    limits.max_a = sanitize(limits.max_a, 0.5F);
    if (limits.min_a > limits.max_a) {
        std::swap(limits.min_a, limits.max_a);
    }
    limits.min_b = sanitize(limits.min_b, -0.5F);
    limits.max_b = sanitize(limits.max_b, 0.5F);
    if (limits.min_b > limits.max_b) {
        std::swap(limits.min_b, limits.max_b);
    }
    limits.rest_a = std::clamp(sanitize(limits.rest_a, 0.0F), limits.min_a, limits.max_a);
    limits.rest_b = std::clamp(sanitize(limits.rest_b, 0.0F), limits.min_b, limits.max_b);
    limits.return_spring = std::max(sanitize(limits.return_spring, 0.0F), 0.0F);
    limits.damping = std::max(sanitize(limits.damping, 8.0F), 0.0F);
    limits_ = limits;
    clamp_state();
}

void JointControl::set_values(float a, float b) {
    if (std::isfinite(a)) {
        value_a_ = a;
        speed_a_ = 0.0F;
    }
    if (std::isfinite(b)) {
        value_b_ = (limits_.kind == JointKind::Gimbal) ? b : limits_.rest_b;
        speed_b_ = 0.0F;
    }
    clamp_state();
}

void JointControl::step_hand(const Stand& parent, const globe::Place& hand_place,
                             float step_seconds) {
    const float dt = std::clamp(sanitize(step_seconds, 0.0F), 0.0F, kMaxStepSeconds);
    if (dt <= 0.0F || !parent.place.is_valid() || !hand_place.is_valid()) {
        return;
    }
    const Real3 world_delta = Real3::from(hand_place - parent.place);
    const Real3 local_hand = parent.turn.back().apply(world_delta) - limits_.anchor_offset;

    float target_a = value_a_;
    float target_b = limits_.rest_b;
    if (limits_.kind == JointKind::Slider) {
        target_a = std::clamp(-local_hand.z, limits_.min_a, limits_.max_a);
    } else {
        const float yz_len = std::hypot(local_hand.y, local_hand.z);
        if (yz_len > kMinVectorLen) {
            target_a = std::clamp(std::atan2(-local_hand.z, local_hand.y),
                                  limits_.min_a, limits_.max_a);
        }
        if (limits_.kind == JointKind::Gimbal) {
            const float total_len = local_hand.length();
            if (total_len > kMinVectorLen) {
                target_b = std::clamp(std::atan2(local_hand.x, yz_len),
                                      limits_.min_b, limits_.max_b);
            }
        }
    }

    const float damp = std::max(limits_.damping, kHandTrackingDamping);
    step_axis(value_a_, speed_a_, target_a, kHandTrackingStiffness, damp, dt,
              limits_.min_a, limits_.max_a);
    if (limits_.kind == JointKind::Gimbal) {
        step_axis(value_b_, speed_b_, target_b, kHandTrackingStiffness, damp, dt,
                  limits_.min_b, limits_.max_b);
    } else {
        value_b_ = limits_.rest_b;
        speed_b_ = 0.0F;
    }
    clamp_state();
}

void JointControl::step_free(float step_seconds) {
    const float dt = std::clamp(sanitize(step_seconds, 0.0F), 0.0F, kMaxStepSeconds);
    if (dt <= 0.0F) {
        return;
    }
    step_axis(value_a_, speed_a_, limits_.rest_a, limits_.return_spring, limits_.damping, dt,
              limits_.min_a, limits_.max_a);
    if (limits_.kind == JointKind::Gimbal) {
        step_axis(value_b_, speed_b_, limits_.rest_b, limits_.return_spring, limits_.damping, dt,
                  limits_.min_b, limits_.max_b);
    } else {
        value_b_ = limits_.rest_b;
        speed_b_ = 0.0F;
    }
    clamp_state();
}

float JointControl::unit_a() const { return to_unit(value_a_, limits_.min_a, limits_.max_a); }

float JointControl::unit_b() const {
    return limits_.kind == JointKind::Gimbal ? to_unit(value_b_, limits_.min_b, limits_.max_b)
                                             : 0.0F;
}

float JointControl::normalized_a() const { return unit_a() * 2.0F - 1.0F; }

float JointControl::normalized_b() const {
    return limits_.kind == JointKind::Gimbal ? (unit_b() * 2.0F - 1.0F) : 0.0F;
}

Stand JointControl::handle_stand(const Stand& parent) const {
    const Turn parent_turn = parent.turn.normalized();
    if (limits_.kind == JointKind::Slider) {
        const Real3 local_pos = limits_.anchor_offset + Real3{0.0F, 0.0F, -value_a_};
        return {moved_on(parent.place, parent_turn.apply(local_pos)), parent_turn};
    }

    const Turn pitch = axis_turn({1.0F, 0.0F, 0.0F}, -value_a_);
    const Turn local_turn =
        limits_.kind == JointKind::Gimbal
            ? (pitch * axis_turn({0.0F, 0.0F, 1.0F}, -value_b_)).normalized()
            : pitch;
    const Real3 handle_local =
        limits_.anchor_offset + local_turn.apply({0.0F, limits_.handle_length, 0.0F});
    return {moved_on(parent.place, parent_turn.apply(handle_local)),
            (parent_turn * local_turn).normalized()};
}

void JointControl::clamp_axis(float& value, float& speed, float min_v, float max_v) {
    if (value < min_v) {
        value = min_v;
        if (speed < 0.0F) {
            speed = 0.0F;
        }
    } else if (value > max_v) {
        value = max_v;
        if (speed > 0.0F) {
            speed = 0.0F;
        }
    }
}

void JointControl::clamp_state() {
    clamp_axis(value_a_, speed_a_, limits_.min_a, limits_.max_a);
    if (limits_.kind != JointKind::Gimbal) {
        value_b_ = limits_.rest_b;
        speed_b_ = 0.0F;
        return;
    }
    clamp_axis(value_b_, speed_b_, limits_.min_b, limits_.max_b);
    if (!limits_.circular_limit) {
        return;
    }
    const float rad_a = 0.5F * (limits_.max_a - limits_.min_a);
    const float rad_b = 0.5F * (limits_.max_b - limits_.min_b);
    if (rad_a <= kMinSpan || rad_b <= kMinSpan) {
        return;
    }
    const float mid_a = 0.5F * (limits_.min_a + limits_.max_a);
    const float mid_b = 0.5F * (limits_.min_b + limits_.max_b);
    const float na = (value_a_ - mid_a) / rad_a;
    const float nb = (value_b_ - mid_b) / rad_b;
    const float r = std::hypot(na, nb);
    if (r > 1.0F) {
        value_a_ = mid_a + (na / r) * rad_a;
        value_b_ = mid_b + (nb / r) * rad_b;
        const float outward = (speed_a_ / rad_a) * (na / r) + (speed_b_ / rad_b) * (nb / r);
        if (outward > 0.0F) {
            speed_a_ = 0.0F;
            speed_b_ = 0.0F;
        }
    }
}

void JointControl::step_axis(float& value, float& speed, float target, float stiffness,
                             float damping, float dt, float min_v, float max_v) {
    // Unconditionally stable implicit spring-damper integration.
    const float denom = 1.0F + dt * damping + dt * dt * stiffness;
    const float next_speed = (speed - dt * stiffness * (value - target)) / denom;
    const float raw_value = value + dt * next_speed;
    if (raw_value <= min_v) {
        value = min_v;
        speed = 0.0F;
    } else if (raw_value >= max_v) {
        value = max_v;
        speed = 0.0F;
    } else {
        value = raw_value;
        speed = next_speed;
    }
}

}  // namespace vw::physics
