#include <VWClient/App/LaunchSetting.hpp>

#import <Foundation/Foundation.h>

namespace vw::client {

std::string LaunchSetting::text([[maybe_unused]] const std::string& name,
                                const std::string& built_in) {
#ifdef VW_DEVELOPMENT
    // Not the saved settings: they may hold a value from an older version.
    NSDictionary* arguments =
        [NSUserDefaults.standardUserDefaults volatileDomainForName:NSArgumentDomain];
    if (NSString* value = [arguments[@(name.c_str())] description]) {
        return value.UTF8String;
    }
#endif
    return built_in;
}

}  // namespace vw::client
