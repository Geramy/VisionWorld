#include <VWClient/App/ServerSetting.hpp>

#include <VWClient/App/LaunchSetting.hpp>

namespace vw::client {

ServerSetting::Door ServerSetting::door() {
    const auto text = LaunchSetting::text("ServerAddress", VW_SERVER_ADDRESS);
    if (text.find_first_not_of(' ') == std::string::npos) {
        return {};
    }
    auto addresses = ServerAddress::parse_list(text);
    if (addresses.empty()) {
        return {nullptr, ConnectionState::BadAddress};
    }
    return {std::make_shared<SocketDoor>(std::move(addresses))};
}

}  // namespace vw::client
