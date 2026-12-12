#include <VWNexusNet/Desk/Neighbourhood.hpp>

#include <netinet/in.h>

#include <cstring>

namespace vw::nexus {
namespace {

constexpr std::size_t kNetworkBytes = 8;
constexpr std::size_t kMappedPrefixBytes = 12;

}  // namespace

std::string Neighbourhood::of(const net::SocketAddress& address) {
    if (address.family() != AF_INET6) {
        const auto ipv4 = htonl(address.ipv4().value_or(0));
        return {reinterpret_cast<const char*>(&ipv4), sizeof(ipv4)};
    }
    sockaddr_in6 ipv6{};
    std::memcpy(&ipv6, address.data(), sizeof(ipv6));
    const auto* const bytes = reinterpret_cast<const char*>(&ipv6.sin6_addr);
    return IN6_IS_ADDR_V4MAPPED(&ipv6.sin6_addr)
               ? std::string{bytes + kMappedPrefixBytes, sizeof(in_addr)}
               : std::string{bytes, kNetworkBytes};
}

}  // namespace vw::nexus
