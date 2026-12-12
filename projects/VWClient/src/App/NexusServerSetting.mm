#include <VWClient/App/ServerSetting.hpp>

#include <VWClient/App/LaunchSetting.hpp>

#import <Foundation/Foundation.h>

#include <stdexcept>
#include <string_view>

namespace vw::client {
namespace {

#ifndef VW_DEVELOPMENT
static_assert(std::string_view{VW_DESK}.empty() || !std::string_view{VW_NEXUS_KEY}.empty(),
              "Players need VW_NEXUS_KEY, or whoever controls the domain of the network "
              "could show them another one");
#endif

std::filesystem::path private_directory() {
    NSString* support = NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory,
                                                            NSUserDomainMask, YES).firstObject;
    return std::filesystem::path{support.UTF8String} / "Nexus";
}

}  // namespace

ServerSetting::Door ServerSetting::door() {
    const auto desk = LaunchSetting::text("Desk", VW_DESK);
    if (desk.empty()) {
        return {};
    }
    try {
        nexus::NetworkSettings network;
        network.domain = LaunchSetting::text("NexusDomain", network.domain);
        network.region = LaunchSetting::text("NexusRegion", network.region);
        network.server = LaunchSetting::text("NexusServer", VW_NEXUS_SERVER);
        network.port = static_cast<std::uint16_t>(
            std::stoi(LaunchSetting::text("NexusPort", std::to_string(network.port))));
        network.genesis_key = LaunchSetting::text("NexusKey", VW_NEXUS_KEY);
        network.ca_file = LaunchSetting::text("NexusCa", "");
        return {std::make_shared<NexusDoor>(NexusDoor::Settings{
            network, nexus::DeskSettings::from(desk, LaunchSetting::text("DeskKey", VW_DESK_KEY)),
            private_directory()})};
    } catch (const std::logic_error&) {
        return {nullptr, ConnectionState::BadAddress};
    }
}

}  // namespace vw::client
