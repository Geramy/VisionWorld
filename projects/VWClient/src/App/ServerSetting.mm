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
    // For vw_trusting_server; every other server sends an app away that has this.
    const auto test_person = LaunchSetting::text("TestPerson", VW_TEST_PERSON);
    return {std::make_shared<SocketDoor>(std::move(addresses), test_person)};
}

}  // namespace vw::client
