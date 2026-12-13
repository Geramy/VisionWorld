#include <VWClientCore/Movement/PinchControls.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

constexpr auto kPi = std::numbers::pi_v<float>;

struct Offset {
    float x;
    float z;
};

Offset turned(const Offset& offset, float yaw) {
    const auto c = std::cos(yaw);
    const auto s = std::sin(yaw);
    return {offset.x * c + offset.z * s, offset.z * c - offset.x * s};
}

/// Makes it easy to push straight ahead or back, and leaves straight sideways as it
/// is. `angle` is from straight ahead.
float straightened(float angle) {
    constexpr auto kStraight = PinchControls::kStraightDegrees * kPi / 180.0F;
    constexpr auto kSideways = kPi / 2;
    const auto from_sideways = std::abs(angle) - kSideways;
    const auto stretched = std::clamp(from_sideways * kSideways / (kSideways - kStraight), -kSideways,
                                      kSideways);
    return std::copysign(kSideways + stretched, angle);
}

}  // namespace

WalkInput PinchControls::read(const std::optional<Pinch>& pinch, const BodyCarry::Body& body,
                              float seconds) {
    if (!pinch) {
        return {};
    }
    grip_.silent_seconds += seconds;
    if (grip_.hand.number != pinch->number) {
        grip_ = {.hand = *pinch,
                 .carry = {*pinch, body},
                 .stick = {pinch->x, pinch->z, body.head.yaw},
                 .stick_height = pinch->y};
    } else if (grip_.hand.x != pinch->x || grip_.hand.y != pinch->y || grip_.hand.z != pinch->z) {
        const auto passed = grip_.silent_seconds;
        carry_stick(*pinch, body);
        measure_speed(pushed(*pinch), passed);
    }
    pull_stick(*pinch, seconds);
    grip_.last = pushed(*pinch);
    if (grip_.is_pushing) {
        follow(grip_.last, seconds);
    } else if (starts(grip_.last)) {
        grip_.smooth = grip_.push = grip_.last;
    } else {
        return {};
    }

    const auto& push = grip_.push;
    const auto length = std::hypot(push.right, push.forward);
    // Trembling around the start must not stop and start the walk.
    const auto still = reach_.start - kTrembleMetres;
    grip_.is_pushing = length > still;
    if (!grip_.is_pushing) {
        return {};
    }
    const auto walked = std::min((length - still) / (reach_.full_walk - still), 1.0F);
    // Slow walking gets more of the way than fast walking.
    const auto share = walked * std::sqrt(walked);
    const auto run =
        may_run_ ? std::clamp((length - reach_.run) / (reach_.full_run - reach_.run), 0.0F, 1.0F)
                 : 0.0F;
    const auto angle = straightened(std::atan2(push.right, push.forward));
    return {.right = std::sin(angle) * share, .forward = std::cos(angle) * share, .run = run};
}

float PinchControls::onward() const {
    // Hands report at least this often while they move.
    constexpr float kStillSeconds = 0.06F;
    const auto& push = grip_.push;
    const auto& speed = grip_.per_second;
    const auto length = std::hypot(push.right, push.forward);
    if (length <= 0.0F || grip_.silent_seconds > kStillSeconds) {
        return 0.0F;
    }
    return (speed.right * push.right + speed.forward * push.forward) / length;
}

/// What the body does is not a push, so the stick goes with it.
void PinchControls::carry_stick(const Pinch& pinch, const BodyCarry::Body& body) {
    const auto way = grip_.carry.update(pinch, body, grip_.silent_seconds);
    auto& stick = grip_.stick;
    const auto to_stick = turned({stick.x - grip_.hand.x, stick.z - grip_.hand.z}, way.turn);
    stick = {grip_.hand.x + way.x + to_stick.x, grip_.hand.z + way.z + to_stick.z,
             stick.yaw + way.turn};
    grip_.stick_height += way.y;
    grip_.hand = pinch;
    grip_.silent_seconds = 0.0F;
}

PinchControls::Push PinchControls::pushed(const Pinch& pinch) const {
    const auto& stick = grip_.stick;
    const auto from_stick = turned({pinch.x - stick.x, pinch.z - stick.z}, -stick.yaw);
    return {from_stick.x, pinch.y - grip_.stick_height - from_stick.z};
}

/// From 0 to 1, how much the body moves. A hand does not come along with it exactly.
float PinchControls::unsureness() const {
    constexpr float kMuchMetres = 0.016F;
    return std::min(grip_.carry.recent_metres() / kMuchMetres, 1.0F);
}

bool PinchControls::starts(const Push& push) const {
    constexpr float kExtraMetres = 0.008F;
    return std::hypot(push.right, push.forward) >= reach_.start + kExtraMetres * unsureness();
}

/// Beyond a full push the stick comes along, so that moving back slows down at once. A
/// hand that only rests takes it along slowly.
void PinchControls::pull_stick(const Pinch& pinch, float seconds) {
    constexpr float kRestSeconds = 3.0F;
    constexpr float kRestSecondsInMotion = 1.0F;
    const auto push = pushed(pinch);
    const auto length = std::hypot(push.right, push.forward);
    const auto furthest = (may_run_ ? reach_.full_run : reach_.full_walk) + kTrembleMetres;
    auto share = length > furthest ? 1.0F - furthest / length : 0.0F;
    if (!grip_.is_pushing) {
        const auto rest = std::lerp(kRestSeconds, kRestSecondsInMotion, unsureness());
        share = std::max(share, 1.0F - std::exp(-seconds / rest));
    }
    grip_.stick.x = std::lerp(grip_.stick.x, pinch.x, share);
    grip_.stick.z = std::lerp(grip_.stick.z, pinch.z, share);
    grip_.stick_height = std::lerp(grip_.stick_height, pinch.y, share);
}

void PinchControls::measure_speed(const Push& push, float seconds) {
    constexpr float kRecentSeconds = 0.03F;
    if (seconds <= 0.0F) {
        return;
    }
    const auto passed = 1.0F - std::exp(-seconds / kRecentSeconds);
    auto& speed = grip_.per_second;
    speed = {std::lerp(speed.right, (push.right - grip_.last.right) / seconds, passed),
             std::lerp(speed.forward, (push.forward - grip_.last.forward) / seconds, passed)};
}

/// Goes after the hand at once when it leaves the circle in which it trembles, and
/// only slowly within.
void PinchControls::follow(const Push& push, float seconds) {
    constexpr float kSmoothSeconds = 0.08F;
    constexpr float kSettleSeconds = 1.0F;
    const auto passed = 1.0F - std::exp(-seconds / kSmoothSeconds);
    auto& smooth = grip_.smooth;
    auto& steady = grip_.push;
    smooth = {std::lerp(smooth.right, push.right, passed),
              std::lerp(smooth.forward, push.forward, passed)};
    const Push rest{smooth.right - steady.right, smooth.forward - steady.forward};
    const auto length = std::hypot(rest.right, rest.forward);
    const auto outside = length > kTrembleMetres ? 1.0F - kTrembleMetres / length : 0.0F;
    const auto share = std::max(outside, 1.0F - std::exp(-seconds / kSettleSeconds));
    steady = {steady.right + rest.right * share, steady.forward + rest.forward * share};
}

}  // namespace vw::client
