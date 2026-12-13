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
    constexpr float kButtonAtSeconds = 1.6F;
    constexpr float kWalkAtSeconds = 5.5F;
    constexpr float kWalkSeconds = 1.5F;
    constexpr float kPullSeconds = 1.0F;
    constexpr float kPullMetres = 0.25F;
    if (every_seconds_ <= 0.0F || buttons.empty() || !buttons.front()) {
        return;
    }
    now_ += seconds;
    if (now_ >= every_seconds_) {
        now_ = 0.0F;
        ++round_;
    }
    const auto& first = *buttons.front();
    const auto& button = buttons[(1 + round_ / 2) % buttons.size()];
    if (now_ <= seconds) {
        was_folded_ = !button;
    }
    const auto number = round_ * 4 + 1;
    const auto hand = round_ % 2 == 0 ? Hand::Left : Hand::Right;
    const auto chosen = now_ - kButtonAtSeconds;
    const auto walked = now_ - kWalkAtSeconds;
    const auto pulled = now_ - every_seconds_ / 2;
    if (was_folded_ && now_ < kQuickSeconds) {
        hands_.pretend(in_hand(hand, pinch(number, first, 0.0F)));
    } else if (button && chosen >= 0.0F && chosen < kQuickSeconds) {
        hands_.pretend(in_hand(hand, pinch(number + 1, *button, 0.0F)));
    } else if (walked >= 0.0F && walked < kWalkSeconds) {
        const Ray level{{head.x, head.y, head.z}, {-std::sin(head.yaw), 0.0F, -std::cos(head.yaw)}};
        hands_.pretend(in_hand(Hand::Left, {.number = number + 2, .ray = level}));
    } else if (pulled >= 0.0F && pulled < kPullSeconds) {
        hands_.pretend(in_hand(hand, pinch(number + 3, first, kPullMetres * pulled / kPullSeconds)));
    } else {
        hands_.pretend({});
    }
}

}  // namespace vw::client
