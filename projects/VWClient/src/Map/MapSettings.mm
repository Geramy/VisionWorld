#include <VWClient/Map/MapSettings.hpp>

#import <Foundation/Foundation.h>

namespace vw::client {
namespace {

NSString* const kShow = @"ShowMap";
NSString* const kFold = @"FoldMap";

NSUserDefaults* settings() {
    static NSUserDefaults* const settings = [] {
        [NSUserDefaults.standardUserDefaults registerDefaults:@{kShow : @YES, kFold : @NO}];
        return NSUserDefaults.standardUserDefaults;
    }();
    return settings;
}

}  // namespace

bool MapSettings::is_shown() {
    return [settings() boolForKey:kShow];
}

bool MapSettings::is_folded() {
    return [settings() boolForKey:kFold];
}

void MapSettings::set_folded(bool is_folded) {
    [settings() setBool:is_folded forKey:kFold];
}

}  // namespace vw::client
