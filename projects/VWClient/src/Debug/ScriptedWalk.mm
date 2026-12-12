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
    Moment{11, 1, 0, -90},      Moment{12, 1, 0.095F, -90}, Moment{18, 1, 0.095F, -90},
    Moment{19, 1, 0.17F, -90},  Moment{24, 1, 0.17F, -90},  Moment{26, 1, 0.17F, -45},
    Moment{30, 1, 0.17F, -135}, Moment{32, 1, 0.17F, -90},  Moment{48, 1, 0.17F, -90},
    Moment{49, 0, 0, -90},      Moment{50, 0, 0, -90},      Moment{53, 0, 0, 90},
};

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

}  // namespace

ScriptedWalk::ScriptedWalk(HandReader& hands, HeadTracker& head)
    : hands_(hands),
      head_(head),
      is_on_([NSUserDefaults.standardUserDefaults boolForKey:@"ScriptedWalk"]) {}

void ScriptedWalk::advance(float seconds) {
    if (!is_on_) {
        return;
    }
    now_ += seconds;
    const auto yaw = moment_at(now_).degrees_left * std::numbers::pi_v<float> / 180.0F;
    head_.pretend_to_turn(yaw - yaw_);
    yaw_ = yaw;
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
