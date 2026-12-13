#include <VWClient/App/ServerSetting.hpp>

#include <VWClient/App/LaunchSetting.hpp>
#include <VWClient/App/TestServer.hpp>

namespace vw::client {

ServerSetting::Door ServerSetting::door() {
    // A script that starts the app with a server of its own gets that one.
    const auto tested = TestServer::address();
    const auto text =
        LaunchSetting::text("ServerAddress", tested.empty() ? VW_SERVER_ADDRESS : tested);
    const bool is_tested = !tested.empty() && text == tested;
    if (text.find_first_not_of(' ') == std::string::npos) {
        return {};
    }
    auto addresses = ServerAddress::parse_list(text);
    if (addresses.empty()) {
        return {nullptr, ConnectionState::BadAddress};
    }
    // For vw_trusting_server; every other server sends an app away that has this.
    const auto test_person = LaunchSetting::text(
        "TestPerson", is_tested ? TestServer::person() : VW_TEST_PERSON);
    return {std::make_shared<SocketDoor>(std::move(addresses), test_person)};
}

}  // namespace vw::client
