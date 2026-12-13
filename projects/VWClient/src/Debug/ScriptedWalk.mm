#include <VWClient/Debug/ScriptedWalk.hpp>

#import <Foundation/Foundation.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <numbers>

namespace vw::client {
namespace {

/// The push and the turn change evenly from one moment to the next.
struct Moment {
    float seconds;
    /// 0 for no pinch.
    std::uint32_t pinch;
    float metres;
    float degrees_left;
};

constexpr std::array kScript{
    Moment{0, 0, 0, 0},         Moment{8, 0, 0, 0},         Moment{9.5F, 0, 0, -90},
    Moment{11, 1, 0, -90},      Moment{12, 1, 0.033F, -90}, Moment{18, 1, 0.033F, -90},
    Moment{19, 1, 0.12F, -90},  Moment{24, 1, 0.12F, -90},  Moment{26, 1, 0.12F, -45},
    Moment{30, 1, 0.12F, -135}, Moment{32, 1, 0.12F, -90},  Moment{48, 1, 0.12F, -90},
    Moment{49, 0, 0, -90},      Moment{50, 0, 0, -90},      Moment{53, 0, 0, 90},
};

/// When they hop, in seconds.
constexpr float kStandingHop = 5.0F;
constexpr float kRunningHop = 21.0F;

Moment moment_at(float seconds) {
    const auto next = std::ranges::upper_bound(kScript, seconds, {}, &Moment::seconds);
    const auto& from = *std::prev(next);
    if (next == kScript.end()) {
        return from;
    }
    const auto progress = (seconds - from.seconds) / (next->seconds - from.seconds);
    return {seconds, from.pinch, std::lerp(from.metres, next->metres, progress),
            std::lerp(from.degrees_left, next->degrees_left, progress)};
}

/// A hop from a standing start, in metres above standing: bend, push off, fly, land.
float hop_at(float seconds) {
    constexpr float kBend = 0.15F;
    constexpr float kBendSeconds = 0.4F;
    constexpr float kTakeoffSpeed = 2.2F;
    constexpr float kPushSeconds = 2.0F * kBend / kTakeoffSpeed;
    constexpr float kGravity = 9.81F;
    if (seconds < 0.0F) {
        return 0.0F;
    }
    if (seconds < kBendSeconds) {
        return -kBend * 0.5F * (1.0F - std::cos(std::numbers::pi_v<float> * seconds / kBendSeconds));
    }
    seconds -= kBendSeconds;
    if (seconds < kPushSeconds) {
        return -kBend + 0.5F * kTakeoffSpeed / kPushSeconds * seconds * seconds;
    }
    seconds -= kPushSeconds;
    return std::max(kTakeoffSpeed * seconds - 0.5F * kGravity * seconds * seconds, 0.0F);
}

}  // namespace

ScriptedWalk::ScriptedWalk(HandReader& hands, HeadTracker& head)
    : hands_(hands),
      head_(head),
      is_on_([NSUserDefaults.standardUserDefaults boolForKey:@"ScriptedWalk"]) {
    if (is_on_) {
        // It moves the hand.
        [NSUserDefaults.standardUserDefaults registerDefaults:@{@"SteerByHand" : @YES}];
    }
}

void ScriptedWalk::advance(float seconds) {
    if (!is_on_) {
        return;
    }
    now_ += seconds;
    const auto yaw = moment_at(now_).degrees_left * std::numbers::pi_v<float> / 180.0F;
    head_.pretend_to_turn(yaw - yaw_);
    yaw_ = yaw;
    head_.pretend_to_rise(hop_at(now_ - kStandingHop) + hop_at(now_ - kRunningHop));
    if (now_ >= next_report_at_) {
        move_hand(now_);
    }
}

/// Like a real hand, this one trembles and reports late and unevenly.
void ScriptedWalk::move_hand(float seconds) {
    constexpr float kReportSeconds = 1.0F / 30.0F;
    constexpr float kTrembleMetres = 0.003F;
    const auto moment = moment_at(seconds);
    const auto wobble = [&](float per_second) {
        return std::sin(seconds * per_second) + std::sin(seconds * per_second * 2.7F);
    };
    next_report_at_ = seconds + kReportSeconds * (1.0F + 0.2F * wobble(31.0F));
    if (moment.pinch == 0) {
        hands_.pretend({});
        return;
    }
    // The pinch starts when the body faces east, so that is where it pushes.
    const Pinch pinch{moment.pinch, 0.4F + moment.metres + kTrembleMetres / 2 * wobble(23.0F), 1.0F,
                      -0.2F + kTrembleMetres / 2 * wobble(37.0F)};
    hands_.pretend({.walking = pinch, .other = {}});
}

}  // namespace vw::client
