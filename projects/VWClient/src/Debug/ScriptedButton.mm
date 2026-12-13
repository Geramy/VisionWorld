#include <VWClient/Debug/ScriptedButton.hpp>

#import <Foundation/Foundation.h>
#include <simd/simd.h>

#include <cmath>

namespace vw::client {
namespace {

simd_float3 vector(const wire::Vec3& v) {
    return {v.x(), v.y(), v.z()};
}

/// The button faces the player, so they look at it along the way that it faces.
Pinch pinch(std::uint32_t number, const RoundTarget& button, float forward) {
    const auto towards = simd_normalize(simd_cross(vector(button.right), vector(button.up)));
    const auto eyes = vector(button.centre) + towards;
    return {.number = number,
            .x = -0.3F,
            .y = 1.0F,
            .z = -0.3F - forward,
            .ray = Ray{{eyes.x, eyes.y, eyes.z}, {-towards.x, -towards.y, -towards.z}}};
}

/// In the hand that it is of.
HeldPinches in_hand(Hand hand, Pinch pinch) {
    pinch.hand = hand;
    pinch.use = hand == Hand::Left ? PinchUse::Moves : PinchUse::Clicks;
    return hand == Hand::Left ? HeldPinches{.walking = pinch, .other = {}}
                              : HeldPinches{.walking = {}, .other = pinch};
}

}  // namespace

ScriptedButton::ScriptedButton(HandReader& hands)
    : hands_(hands),
      every_seconds_([NSUserDefaults.standardUserDefaults floatForKey:@"ScriptedButton"]) {}

void ScriptedButton::advance(float seconds, std::span<const std::optional<RoundTarget>> buttons,
                             const HeadPose& head) {
    constexpr float kQuickSeconds = 0.2F;
    constexpr float kWalkAtSeconds = 1.5F;
    constexpr float kWalkSeconds = 1.5F;
    constexpr float kPullSeconds = 1.0F;
    constexpr float kPullMetres = 0.25F;
    if (every_seconds_ <= 0.0F || buttons.empty()) {
        return;
    }
    now_ += seconds;
    if (now_ >= every_seconds_) {
        now_ = 0.0F;
        ++round_;
    }
    const auto& button = buttons[round_ / 2 % buttons.size()];
    if (!button) {
        return;
    }
    const auto number = round_ * 3 + 1;
    const auto hand = round_ % 2 == 0 ? Hand::Left : Hand::Right;
    const auto walked = now_ - kWalkAtSeconds;
    const auto pulled = now_ - every_seconds_ / 2;
    if (now_ < kQuickSeconds) {
        hands_.pretend(in_hand(hand, pinch(number, *button, 0.0F)));
    } else if (walked >= 0.0F && walked < kWalkSeconds) {
        const Ray level{{head.x, head.y, head.z}, {-std::sin(head.yaw), 0.0F, -std::cos(head.yaw)}};
        hands_.pretend(in_hand(Hand::Left, {.number = number + 1, .ray = level}));
    } else if (pulled >= 0.0F && pulled < kPullSeconds) {
        hands_.pretend(
            in_hand(hand, pinch(number + 2, *button, kPullMetres * pulled / kPullSeconds)));
    } else {
        hands_.pretend({});
    }
}

}  // namespace vw::client
