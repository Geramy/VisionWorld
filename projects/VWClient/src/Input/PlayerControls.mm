#include <VWClient/Input/PlayerControls.hpp>

#include <VWClient/Comfort/ComfortSettings.hpp>
#include <VWClient/Input/StickReader.hpp>

#import <Foundation/Foundation.h>

#include <cmath>

namespace vw::client {
namespace {

NSString* const kByHopping = @"JumpByHopping";
NSString* const kBySwinging = @"JumpBySwinging";

bool is_on(NSString* setting) {
    [NSUserDefaults.standardUserDefaults
        registerDefaults:@{kByHopping : @YES, kBySwinging : @YES}];
    return [NSUserDefaults.standardUserDefaults boolForKey:setting];
}

}  // namespace

PlayerControls::PlayerControls(HandReader& hands, const HeadTracker& head)
    : hands_(hands), head_(head), jumps_(is_on(kByHopping), is_on(kBySwinging)) {
    if (is_on(kBySwinging)) {
        hand_tracker_.start();
    }
}

WalkInput PlayerControls::read(const PlayerStance& stance, float seconds) {
    const auto& held = hands_.held();
    const auto sticks_now = StickReader::read();
    const auto jump = read_jump(held.walking || held.other);
    if (is_paused_) {
        walking_hand_.ignore(held);
        hand_.reset();
        is_walking_ = false;
        walk_on_.forget();
        static_cast<void>(sticks_.read(sticks_now));
        return {};
    }
    auto input = read_hands(stance, seconds);
    input.jump = jump;
    const auto sticks = sticks_.read(sticks_now);
    if (std::hypot(sticks.right, sticks.forward) > std::hypot(input.right, input.forward)) {
        input.right = sticks.right;
        input.forward = sticks.forward;
        walk_on_.stop();
    }
    input.turns_right += sticks.turns_right;
    is_walking_ = input.right != 0.0F || input.forward != 0.0F;
    return input;
}

WalkInput PlayerControls::read_hands(const PlayerStance& stance, float seconds) {
    const auto& held = hands_.held();
    const auto& claimed = hands_.claims().claimed();
    pinches_.set_reach(ComfortSettings::gesture(), ComfortSettings::may_run());
    const BodyCarry::Body body{stance, head_.neck_height().value_or(0.0F)};
    hand_ = walking_hand_.choose(held);
    const auto input = pinches_.read(hand_, body, seconds);
    if (!ComfortSettings::walks_on()) {
        walk_on_.forget();
        return input;
    }
    const bool is_pinching = held.walking || held.other || claimed.walking || claimed.other;
    return walk_on_.update(input, is_pinching, pinches_.onward(), seconds);
}

void PlayerControls::notice_absence(double now) {
    constexpr double kLostSeconds = 0.3;
    if (!focus_.has_focus() || now - head_.seen_at() > kLostSeconds) {
        stop_walking_on();
    }
}

JumpInput PlayerControls::read_jump(bool is_pinching) {
    body_ = {.neck_seconds = head_.seen_at(), .neck = head_.neck_height()};
    hand_tracker_.read(body_);
    return jumps_.read(body_, is_pinching);
}

void PlayerControls::set_paused(bool is_paused) {
    is_paused_ = is_paused;
}

}  // namespace vw::client
