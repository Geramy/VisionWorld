#include <VWClient/Debug/ScriptedMap.hpp>

#import <Foundation/Foundation.h>

namespace vw::client {
namespace {

constexpr float kEverySeconds = 4.0F;

/// Looks at its middle from straight ahead.
Ray look_at(const RoundTarget& target) {
    const auto& r = target.right;
    const auto& u = target.up;
    const wire::Vec3 ahead{u.y() * r.z() - u.z() * r.y(), u.z() * r.x() - u.x() * r.z(),
                           u.x() * r.y() - u.y() * r.x()};
    return {wire::Vec3{target.centre.x() - ahead.x(), target.centre.y() - ahead.y(),
                       target.centre.z() - ahead.z()},
            ahead};
}

}  // namespace

ScriptedMap::ScriptedMap(HandReader& hands)
    : hands_(hands), pinch_seconds_([NSUserDefaults.standardUserDefaults floatForKey:@"ScriptedMap"]) {}

void ScriptedMap::advance(float seconds, const std::optional<RoundTarget>& small) {
    if (pinch_seconds_ <= 0.0F || !small) {
        return;
    }
    now_ += seconds;
    if (now_ >= kEverySeconds) {
        now_ = 0.0F;
        ++round_;
    }
    if (round_ == 0 || now_ >= pinch_seconds_) {
        hands_.pretend({});
        return;
    }
    hands_.pretend({.walking = {},
                    .other = Pinch{.number = round_, .ray = look_at(*small)}});
}

}  // namespace vw::client
