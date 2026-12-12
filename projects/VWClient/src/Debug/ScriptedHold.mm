#include <VWClient/Debug/ScriptedHold.hpp>

#import <Foundation/Foundation.h>

namespace vw::client {
namespace {

constexpr float kBrokenOffSeconds = 0.35F;
constexpr float kLongSeconds = 0.8F;

Pinch pinch(std::uint32_t number) {
    // The hand hangs low at the right, and the player looks ahead and a little up.
    return {.number = number,
            .x = 0.3F,
            .y = 1.0F,
            .z = -0.3F,
            .ray = Ray{wire::Vec3{0.0F, 1.6F, 0.0F}, wire::Vec3{0.1F, 0.1F, -0.99F}}};
}

}  // namespace

ScriptedHold::ScriptedHold(HandReader& hands)
    : hands_(hands),
      every_seconds_([NSUserDefaults.standardUserDefaults floatForKey:@"ScriptedHold"]) {}

void ScriptedHold::advance(float seconds) {
    if (every_seconds_ <= 0.0F) {
        return;
    }
    now_ += seconds;
    if (now_ >= every_seconds_) {
        now_ = 0.0F;
        ++round_;
    }
    const auto third = every_seconds_ / 3;
    const auto number = round_ * 4 + 1;
    if (now_ < kBrokenOffSeconds) {
        hands_.pretend({.walking = {}, .other = pinch(number)});
    } else if (now_ >= third && now_ < third + kLongSeconds) {
        hands_.pretend({.walking = pinch(number + 1), .other = pinch(number + 2)});
    } else if (now_ >= 2 * third && now_ < 2 * third + kLongSeconds) {
        hands_.pretend({.walking = {}, .other = pinch(number + 3)});
    } else {
        hands_.pretend({});
    }
}

}  // namespace vw::client
