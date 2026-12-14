#include <VWClient/Comfort/ComfortSettings.hpp>

#include <VWClient/App/WatchedSetting.hpp>

#import <Foundation/Foundation.h>

namespace vw::client {
namespace {

bool is_on(NSString* setting) {
    return [NSUserDefaults.standardUserDefaults boolForKey:setting];
}

bool is_set_to(NSString* setting, NSString* value) {
    return [[NSUserDefaults.standardUserDefaults stringForKey:setting] isEqualToString:value];
}

WalkingSpeed speed_of(NSString* setting) {
    return is_set_to(setting, @"slow")   ? WalkingSpeed::Slow
           : is_set_to(setting, @"fast") ? WalkingSpeed::Fast
                                         : WalkingSpeed::Normal;
}

/// For what is on until somebody turns it off.
bool is_not_off(NSString* setting) {
    NSUserDefaults* settings = NSUserDefaults.standardUserDefaults;
    return [settings objectForKey:setting] == nil || [settings boolForKey:setting];
}

}  // namespace

WalkingWith ComfortSettings::walks_with() {
    return WatchedSetting::now<[] {
        NSString* const kHand = @"WalkWith";
        return is_set_to(kHand, @"right")    ? WalkingWith::Right
               : is_set_to(kHand, @"either") ? WalkingWith::Either
                                             : WalkingWith::Left;
    }>();
}

bool ComfortSettings::steers_by_hand() {
    return WatchedSetting::now<[] { return is_on(@"SteerByHand"); }>();
}

Pace ComfortSettings::pace() {
    const auto speed = WatchedSetting::now<[] { return speed_of(@"WalkingSpeed"); }>();
    return Pace::of(speed, may_run());
}

Pace ComfortSettings::controller_pace() {
    const auto speed = WatchedSetting::now<[] { return speed_of(@"ControllerMoveSpeed"); }>();
    return Pace::of(speed, true);
}

float ComfortSettings::controller_look_speed() {
    const auto speed = WatchedSetting::now<[] { return speed_of(@"ControllerLookSpeed"); }>();
    return speed == WalkingSpeed::Slow ? 0.5F : speed == WalkingSpeed::Fast ? 1.5F : 1.0F;
}

bool ComfortSettings::may_run() {
    return WatchedSetting::now<[] { return is_on(@"Running"); }>();
}

GestureReach ComfortSettings::gesture() {
    return GestureReach::of(WatchedSetting::now<[] {
        NSString* const kGesture = @"WalkingGesture";
        return is_set_to(kGesture, @"small")   ? GestureSize::Small
               : is_set_to(kGesture, @"large") ? GestureSize::Large
                                               : GestureSize::Normal;
    }>());
}

bool ComfortSettings::walks_on() {
    return WatchedSetting::now<[] { return is_on(@"WalkOnAfterFlick"); }>();
}

DarkEdges ComfortSettings::dark_edges() {
    return WatchedSetting::now<[] {
        NSString* const kEdges = @"DarkEdges";
        return is_set_to(kEdges, @"off")      ? DarkEdges::Off
               : is_set_to(kEdges, @"strong") ? DarkEdges::Strong
                                              : DarkEdges::Normal;
    }>();
}

PersonalSpace ComfortSettings::personal_space() {
    return PersonalSpace{WatchedSetting::now<[] {
        NSString* const kSpace = @"PersonalSpace";
        return is_set_to(kSpace, @"normal")  ? PersonalSpace::Size::Normal
               : is_set_to(kSpace, @"large") ? PersonalSpace::Size::Large
                                             : PersonalSpace::Size::Off;
    }>()};
}

bool ComfortSettings::shows_own_arms() {
    return WatchedSetting::now<[] { return is_not_off(@"OwnArms"); }>();
}

bool ComfortSettings::shares_hands() {
    return WatchedSetting::now<[] { return is_not_off(@"ShareHands"); }>();
}

}  // namespace vw::client
