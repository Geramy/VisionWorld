#include <VWNexusNet/Net/TunnelAddress.hpp>

#include <arpa/inet.h>

namespace vw::nexus {

std::optional<TunnelAddress> TunnelAddress::parse(std::string_view text) {
    constexpr std::string_view kOneAddress = "/32";
    if (text.ends_with(kOneAddress)) {
        text.remove_suffix(kOneAddress.size());
    }
    in_addr address{};
    if (inet_pton(AF_INET, std::string{text}.c_str(), &address) != 1) {
        return std::nullopt;
    }
    return TunnelAddress{ntohl(address.s_addr)};
}

std::string TunnelAddress::text() const {
    const auto part = [this](int shift) { return std::to_string((number_ >> shift) & 0xFF); };
    return part(24) + "." + part(16) + "." + part(8) + "." + part(0);
}

}  // namespace vw::nexus
