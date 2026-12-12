#include <VWClient/Map/MapSettings.hpp>

#import <Foundation/Foundation.h>

namespace vw::client {
namespace {

NSString* const kShow = @"ShowMap";
NSString* const kPoint = @"MapPoint";
NSString* const kFold = @"FoldMap";

NSUserDefaults* settings() {
    static NSUserDefaults* const settings = [] {
        [NSUserDefaults.standardUserDefaults
            registerDefaults:@{kShow : @YES, kPoint : @"top_right", kFold : @NO}];
        return NSUserDefaults.standardUserDefaults;
    }();
    return settings;
}

}  // namespace

bool MapSettings::is_shown() {
    return [settings() boolForKey:kShow];
}

HudPoint MapSettings::point() {
    NSString* name = [settings() stringForKey:kPoint];
    const auto point = HudPoints::named(name.UTF8String).value_or(HudPoint::TopRight);
    // Elsewhere is too little room.
    const bool is_corner = point == HudPoint::TopLeft || point == HudPoint::BottomLeft ||
                           point == HudPoint::BottomRight;
    return is_corner ? point : HudPoint::TopRight;
}

bool MapSettings::is_folded() {
    return [settings() boolForKey:kFold];
}

void MapSettings::set_folded(bool is_folded) {
    [settings() setBool:is_folded forKey:kFold];
}

}  // namespace vw::client
