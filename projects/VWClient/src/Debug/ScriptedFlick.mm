#include <VWClient/Debug/ScriptedFlick.hpp>

#import <Foundation/Foundation.h>

namespace vw::client {

ScriptedFlick::ScriptedFlick(HandReader& hands)
    : hands_(hands),
      every_seconds_([NSUserDefaults.standardUserDefaults floatForKey:@"ScriptedFlick"]) {
    if (every_seconds_ > 0.0F) {
        // It moves the hand.
        [NSUserDefaults.standardUserDefaults registerDefaults:@{@"SteerByHand" : @YES}];
    }
}

void ScriptedFlick::advance(float seconds) {
    constexpr float kFlickSeconds = 0.15F;
    constexpr float kMetresPerSecond = 0.4F;
    if (every_seconds_ <= 0.0F) {
        return;
    }
    now_ += seconds;
    if (now_ >= every_seconds_) {
        now_ = 0.0F;
        ++round_;
    }
    const auto number = round_ * 2 + 1;
    const auto since_half = now_ - every_seconds_ / 2;
    if (now_ < kFlickSeconds) {
        hands_.pretend({.walking = {},
                        .other = Pinch{number, 0.2F, 0.9F + kMetresPerSecond * now_, -0.3F}});
    } else if (since_half >= 0.0F && since_half < kFlickSeconds) {
        hands_.pretend({.walking = Pinch{number + 1, -0.2F, 0.9F, -0.3F}, .other = {}});
    } else {
        hands_.pretend({});
    }
}

}  // namespace vw::client
