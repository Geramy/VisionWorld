#include <VWClient/Map/MapSettings.hpp>

#include <VWClient/App/WatchedSetting.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#import <Foundation/Foundation.h>

namespace vw::client {
namespace {

NSString* const kShow = @"ShowMap";
NSString* const kPoint = @"MapPoint";
/// Not "MapFolded", which older versions saved, also by themselves: everyone starts with the
/// button once.
NSString* const kUnfold = @"MapUnfolded";
/// The sector, then the place in it.
NSString* const kMark = @"MapMark";

NSUserDefaults* settings() {
    static NSUserDefaults* const settings = [] {
        [NSUserDefaults.standardUserDefaults
            registerDefaults:@{kShow : @YES, kPoint : @"top_right", kUnfold : @NO}];
        return NSUserDefaults.standardUserDefaults;
    }();
    return settings;
}

}  // namespace

bool MapSettings::is_shown() {
    return WatchedSetting::now<[]() -> bool { return [settings() boolForKey:kShow]; }>();
}

HudPoint MapSettings::point() {
    const auto point = WatchedSetting::now<[] {
        NSString* name = [settings() stringForKey:kPoint];
        return HudPoints::named(name.UTF8String).value_or(HudPoint::TopRight);
    }>();
    // Elsewhere is too little room.
    const bool is_corner = point == HudPoint::TopLeft || point == HudPoint::BottomLeft ||
                           point == HudPoint::BottomRight;
    return is_corner ? point : HudPoint::TopRight;
}

bool MapSettings::is_folded() {
    return !WatchedSetting::now<[]() -> bool { return [settings() boolForKey:kUnfold]; }>();
}

void MapSettings::set_folded(bool is_folded) {
    [settings() setBool:!is_folded forKey:kUnfold];
}

std::optional<wire::WorldPosition> MapSettings::mark() {
    NSArray* numbers = [settings() arrayForKey:kMark];
    if (numbers.count != 5) {
        return std::nullopt;
    }
    const auto number = [&](NSUInteger i) -> NSNumber* {
        return [numbers[i] isKindOfClass:NSNumber.class] ? numbers[i] : @(NAN);
    };
    const wire::WorldPosition place{
        number(0).intValue, number(1).intValue,
        wire::Vec3{number(2).floatValue, number(3).floatValue, number(4).floatValue}};
    return is_valid(place) ? std::optional{place} : std::nullopt;
}

void MapSettings::set_mark(const std::optional<wire::WorldPosition>& place) {
    if (!place) {
        [settings() removeObjectForKey:kMark];
        return;
    }
    const auto& local = place->local();
    [settings() setObject:@[
        @(place->sector_x()), @(place->sector_z()), @(local.x()), @(local.y()), @(local.z())
    ]
                   forKey:kMark];
}

}  // namespace vw::client
