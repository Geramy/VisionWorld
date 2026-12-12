#include <VWNexusNet/Desk/DeskSettings.hpp>

#include <VWClientCore/Net/ServerAddress.hpp>

#include <stdexcept>

namespace vw::nexus {

DeskSettings DeskSettings::from(const std::string& address, const std::string& key) {
    const auto has_port = address.find(':') != std::string::npos;
    const auto where = client::ServerAddress::parse(
        has_port ? address : address + ":" + std::to_string(kUsualPort));
    const auto owner = PublicKey::parse(key);
    if (!where || !owner) {
        throw std::invalid_argument("the desk needs an address, as host:port, and a key");
    }
    return {where->host, where->port, *owner};
}

}  // namespace vw::nexus
