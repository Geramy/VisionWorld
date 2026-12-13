#include <VWClient/Map/MapSettings.hpp>

#include <VWClient/App/WatchedSetting.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#import <Foundation/Foundation.h>

namespace vw::client {
namespace {

NSString* const kShow = @"ShowMap";
/// Not "MapFolded", which older versions saved, also by themselves: everyone starts with the
/// button once.
NSString* const kUnfold = @"MapUnfolded";
/// The three numbers of a globe::Place. "MapMark" had a place on the flat world.
NSString* const kMark = @"MapMarkOnPlanet";

NSUserDefaults* settings() {
    static NSUserDefaults* const settings = [] {
        [NSUserDefaults.standardUserDefaults
            registerDefaults:@{kShow : @YES, kUnfold : @NO}];
        return NSUserDefaults.standardUserDefaults;
    }();
    return settings;
}

}  // namespace

bool MapSettings::is_shown() {
    return WatchedSetting::now<[]() -> bool { return [settings() boolForKey:kShow]; }>();
}

bool MapSettings::is_folded() {
    return !WatchedSetting::now<[]() -> bool { return [settings() boolForKey:kUnfold]; }>();
}

void MapSettings::set_folded(bool is_folded) {
    [settings() setBool:!is_folded forKey:kUnfold];
}

std::optional<wire::WorldPosition> MapSettings::mark() {
    NSArray* numbers = [settings() arrayForKey:kMark];
    if (numbers.count != 3) {
        return std::nullopt;
    }
    const auto number = [&](NSUInteger i) -> NSNumber* {
        return [numbers[i] isKindOfClass:NSNumber.class] ? numbers[i] : @0;
    };
    const wire::WorldPosition place{number(0).longLongValue, number(1).longLongValue,
                                    number(2).longLongValue};
    return is_valid(place) ? std::optional{place} : std::nullopt;
}

void MapSettings::set_mark(const std::optional<wire::WorldPosition>& place) {
    if (!place) {
        [settings() removeObjectForKey:kMark];
        return;
    }
    [settings() setObject:@[ @(place->x()), @(place->y()), @(place->z()) ] forKey:kMark];
}

}  // namespace vw::client
