#include <VWClient/App/ServerSetting.hpp>

#import <Foundation/Foundation.h>

#include <string>
#include <utility>

namespace vw::client {

namespace {

/// A setting that development builds take from the launch arguments.
std::string setting(NSString* name, const char* built_in) {
#ifdef VW_DEVELOPMENT
    // Not the saved settings: they may hold an address from an older version.
    NSDictionary* arguments =
        [NSUserDefaults.standardUserDefaults volatileDomainForName:NSArgumentDomain];
    if (NSString* value = [arguments[name] description]) {
        return value.UTF8String;
    }
#endif
    return built_in;
}

}  // namespace

ServerSetting::Door ServerSetting::door() {
    const auto text = setting(@"ServerAddress", VW_SERVER_ADDRESS);
    if (text.find_first_not_of(' ') == std::string::npos) {
        return {};
    }
    auto addresses = ServerAddress::parse_list(text);
    if (addresses.empty()) {
        return {nullptr, ConnectionState::BadAddress};
    }
    return {std::make_shared<AppDoor>(std::move(addresses))};
}

}  // namespace vw::client
