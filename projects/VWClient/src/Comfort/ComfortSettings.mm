#include <VWClient/Comfort/ComfortSettings.hpp>

#import <Foundation/Foundation.h>

namespace vw::client {
namespace {

bool is_set_to(NSString* setting, NSString* value) {
    return [[NSUserDefaults.standardUserDefaults stringForKey:setting] isEqualToString:value];
}

}  // namespace

Pace ComfortSettings::pace() {
    NSString* const kSpeed = @"WalkingSpeed";
    const auto speed = is_set_to(kSpeed, @"slow")   ? WalkingSpeed::Slow
                       : is_set_to(kSpeed, @"fast") ? WalkingSpeed::Fast
                                                    : WalkingSpeed::Normal;
    return Pace::of(speed, may_run());
}

bool ComfortSettings::may_run() {
    return [NSUserDefaults.standardUserDefaults boolForKey:@"Running"];
}

GestureReach ComfortSettings::gesture() {
    NSString* const kGesture = @"WalkingGesture";
    return GestureReach::of(is_set_to(kGesture, @"small")   ? GestureSize::Small
                            : is_set_to(kGesture, @"large") ? GestureSize::Large
                                                            : GestureSize::Normal);
}

DarkEdges ComfortSettings::dark_edges() {
    NSString* const kEdges = @"DarkEdges";
    return is_set_to(kEdges, @"off")      ? DarkEdges::Off
           : is_set_to(kEdges, @"strong") ? DarkEdges::Strong
                                          : DarkEdges::Normal;
}

}  // namespace vw::client
