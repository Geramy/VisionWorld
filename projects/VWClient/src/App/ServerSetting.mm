#include <VWClient/App/ServerSetting.hpp>

#import <Foundation/Foundation.h>

namespace vw::client {

std::string ServerSetting::addresses() {
#ifdef VW_DEVELOPMENT
    // Not the saved settings: they may hold an address from an older version.
    NSDictionary* arguments =
        [NSUserDefaults.standardUserDefaults volatileDomainForName:NSArgumentDomain];
    if (NSString* address = [arguments[@"ServerAddress"] description]) {
        return address.UTF8String;
    }
#endif
    return VW_SERVER_ADDRESS;
}

}  // namespace vw::client
