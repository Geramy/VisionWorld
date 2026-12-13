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

/// Where its thumb and index finger meet.
std::optional<wire::Vec3> pinch_place(const std::optional<HandJoints>& hand) {
    if (!hand) {
        return std::nullopt;
    }
    const auto& index = hand->fingers.front().back();
    const auto& thumb = hand->fingers.back().back();
    return wire::Vec3{(index.x + thumb.x) / 2, (index.y + thumb.y) / 2, (index.z + thumb.z) / 2};
}

}  // namespace

PlayerControls::PlayerControls(HandReader& hands, const HeadTracker& head)
    : hands_(hands), head_(head), jumps_(is_on(kByHopping), is_on(kBySwinging)) {
    if (is_on(kBySwinging) || ComfortSettings::walks_with() != WalkingWith::Either) {
        hand_tracker_.start();
    }
}

WalkInput PlayerControls::read(const PlayerStance& stance, const Aim& aim, float seconds) {
    const auto& held = hands_.held();
    const auto sticks_now = StickReader::read();
    const auto jump = read_jump(held.walking || held.other);
    if (is_paused_) {
        walking_hand_.ignore(held);
        hand_.reset();
        walking_pinch_.reset();
        walk_on_.forget();
        held_walk_.give_way();
        static_cast<void>(sticks_.read(sticks_now));
        return {};
    }
    auto input = read_hands(stance, aim, seconds);
    const bool is_walking = input.right != 0.0F || input.forward != 0.0F;
    walking_pinch_ = hand_ && is_walking ? std::optional{hand_->number} : std::nullopt;
    input.jump = jump;
    const auto sticks = sticks_.read(sticks_now);
    if (std::hypot(sticks.right, sticks.forward) > std::hypot(input.right, input.forward)) {
        input.right = sticks.right;
        input.forward = sticks.forward;
        input.run = sticks.run;
        input.keeps_way = false;
        stop_walking_on();
    }
    input.turns_right += sticks.turns_right;
    return input;
}

WalkInput PlayerControls::read_hands(const PlayerStance& stance, const Aim& aim, float seconds) {
    /// A share of full walking. A resting hand drifts less than this.
    constexpr float kTakeOver = 0.3F;
    hand_ = walking_hand_.choose(hands_.held().moving());
    held_walk_.set_may_run(ComfortSettings::may_run());
    const bool steers_by_hand = ComfortSettings::steers_by_hand();
    const auto find_goal = [&](const Pinch& pinch) {
        return steers_by_hand && !pinch.ray ? std::nullopt : aim(pinch);
    };
    const auto walk = held_walk_.update(hand_, aim.here, aim.people, seconds, find_goal);
    if (!steers_by_hand) {
        walk_on_.forget();
        return walk;
    }
    const auto push = read_push(stance, seconds);
    const auto share = std::hypot(push.right, push.forward);
    if (share >= kTakeOver || (share > 0.0F && !held_walk_.is_on())) {
        held_walk_.give_way();
        return push;
    }
    return walk;
}

WalkInput PlayerControls::read_push(const PlayerStance& stance, float seconds) {
    pinches_.set_reach(ComfortSettings::gesture(), ComfortSettings::may_run());
    const BodyCarry::Body body{stance, head_.neck_height().value_or(0.0F)};
    const auto input = pinches_.read(hand_, body, seconds);
    if (!ComfortSettings::walks_on()) {
        walk_on_.forget();
        return input;
    }
    const auto held = hands_.held().moving();
    const auto claimed = hands_.claims().claimed().moving();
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
    notice_hands();
    return jumps_.read(body_, is_pinching);
}

void PlayerControls::notice_hands() {
    const auto hands = hand_tracker_.at(head_.seen_at());
    hands_.notice({.is_tracking = hand_tracker_.is_running(),
                   .left = pinch_place(hands.left),
                   .right = pinch_place(hands.right)});
}

void PlayerControls::set_paused(bool is_paused) {
    is_paused_ = is_paused;
}

}  // namespace vw::client
