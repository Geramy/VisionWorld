#include <VWClient/Comfort/ComfortSettings.hpp>

#import <Foundation/Foundation.h>

namespace vw::client {
namespace {

bool is_set_to(NSString* setting, NSString* value) {
    return [[NSUserDefaults.standardUserDefaults stringForKey:setting] isEqualToString:value];
}

/// For what is on until somebody turns it off.
bool is_not_off(NSString* setting) {
    NSUserDefaults* settings = NSUserDefaults.standardUserDefaults;
    return [settings objectForKey:setting] == nil || [settings boolForKey:setting];
}

}  // namespace

WalkingWith ComfortSettings::walks_with() {
    NSString* const kHand = @"WalkWith";
    return is_set_to(kHand, @"right")    ? WalkingWith::Right
           : is_set_to(kHand, @"either") ? WalkingWith::Either
                                         : WalkingWith::Left;
}

bool ComfortSettings::steers_by_hand() {
    return [NSUserDefaults.standardUserDefaults boolForKey:@"SteerByHand"];
}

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

bool ComfortSettings::walks_on() {
    return [NSUserDefaults.standardUserDefaults boolForKey:@"WalkOnAfterFlick"];
}

DarkEdges ComfortSettings::dark_edges() {
    NSString* const kEdges = @"DarkEdges";
    return is_set_to(kEdges, @"off")      ? DarkEdges::Off
           : is_set_to(kEdges, @"strong") ? DarkEdges::Strong
                                          : DarkEdges::Normal;
}

PersonalSpace ComfortSettings::personal_space() {
    NSString* const kSpace = @"PersonalSpace";
    return PersonalSpace{is_set_to(kSpace, @"normal")  ? PersonalSpace::Size::Normal
                         : is_set_to(kSpace, @"large") ? PersonalSpace::Size::Large
                                                       : PersonalSpace::Size::Off};
}

bool ComfortSettings::shows_own_arms() {
    return is_not_off(@"OwnArms");
}

bool ComfortSettings::shares_hands() {
    return is_not_off(@"ShareHands");
}

}  // namespace vw::client
