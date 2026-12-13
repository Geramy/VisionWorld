#include <VWClient/Waypoints/WaypointSettings.hpp>

#include <VWClient/App/WatchedSetting.hpp>

#import <Foundation/Foundation.h>

#include <array>
#include <cstddef>

namespace vw::client {
namespace {

NSString* const kShow = @"ShowWaypoints";
NSString* const kHidden = @"HiddenWaypoints";

/// In the order of WaypointKind. What the player marked is there for as long as the mark.
constexpr std::size_t kChoices = 5;
NSString* name_of(std::size_t choice) {
    static const std::array<NSString*, kChoices> names{@"WaypointsToLand", @"WaypointsToCities",
                                                       @"WaypointsToGroups", @"WaypointsToFriends",
                                                       @"WaypointsToStart"};
    return names[choice];
}

NSUserDefaults* settings() {
    static NSUserDefaults* const settings = [] {
        NSMutableDictionary* usual = [NSMutableDictionary dictionaryWithObject:@YES forKey:kShow];
        for (std::size_t choice = 0; choice < kChoices; ++choice) {
            usual[name_of(choice)] = @YES;
        }
        [NSUserDefaults.standardUserDefaults registerDefaults:usual];
        return NSUserDefaults.standardUserDefaults;
    }();
    return settings;
}

using Choices = std::array<bool, kChoices>;

}  // namespace

bool WaypointSettings::are_shown() {
    return WatchedSetting::now<[]() -> bool { return [settings() boolForKey:kShow]; }>();
}

void WaypointSettings::set_shown(bool are_shown) {
    [settings() setBool:are_shown forKey:kShow];
}

bool WaypointSettings::includes(WaypointKind kind) {
    const auto choices = WatchedSetting::now<[] {
        Choices choices{};
        for (std::size_t choice = 0; choice < kChoices; ++choice) {
            choices[choice] = [settings() boolForKey:name_of(choice)] == YES;
        }
        return choices;
    }>();
    const auto choice = static_cast<std::size_t>(kind);
    return choice >= kChoices || choices[choice];
}

HiddenWaypoints WaypointSettings::hidden() {
    NSString* const text = [settings() stringForKey:kHidden];
    return text == nil ? HiddenWaypoints{} : HiddenWaypoints{text.UTF8String};
}

void WaypointSettings::hide(const Waypoint::Id& id) {
    auto all = hidden();
    all.add(id);
    [settings() setObject:@(all.text().c_str()) forKey:kHidden];
}

}  // namespace vw::client
