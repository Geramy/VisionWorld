#include <VWShared/Net/SocketAddress.hpp>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <netdb.h>
#include <netinet/in.h>
#endif

#include <cstddef>
#include <cstring>
#include <memory>
#include <stdexcept>

namespace vw::net {
namespace {

/// The port sits in the same place for both families.
std::uint16_t& port_of(sockaddr_storage& storage) {
    static_assert(offsetof(sockaddr_in, sin_port) == offsetof(sockaddr_in6, sin6_port));
    return reinterpret_cast<sockaddr_in*>(&storage)->sin_port;
}

in6_addr ipv6_of(const sockaddr_storage& storage) {
    sockaddr_in6 address{};
    std::memcpy(&address, &storage, sizeof(address));
    return address.sin6_addr;
}

}  // namespace

std::vector<SocketAddress> SocketAddress::resolve(const std::string& name, std::uint16_t port) {
#ifdef _WIN32
    static const bool wsa_ready = [] {
        WSADATA data{};
        return WSAStartup(MAKEWORD(2, 2), &data) == 0;
    }();
    (void)wsa_ready;
#endif
    addrinfo wanted{};
    wanted.ai_family = AF_UNSPEC;
    wanted.ai_socktype = SOCK_STREAM;
    addrinfo* found = nullptr;
    if (const auto error = getaddrinfo(name.c_str(), nullptr, &wanted, &found); error != 0) {
        throw std::runtime_error("cannot find '" + name + "': " + gai_strerror(error));
    }
    const std::unique_ptr<addrinfo, decltype(&freeaddrinfo)> owned{found, &freeaddrinfo};

    std::vector<SocketAddress> addresses;
    for (const auto* entry = found; entry != nullptr; entry = entry->ai_next) {
        if (entry->ai_family == AF_INET || entry->ai_family == AF_INET6) {
            SocketAddress address;
            std::memcpy(&address.storage_, entry->ai_addr, entry->ai_addrlen);
            address.size_ = static_cast<socklen_t>(entry->ai_addrlen);
            addresses.push_back(address.with_port(port));
        }
    }
    if (addresses.empty()) {
        throw std::runtime_error("cannot find '" + name + "'");
    }
    return addresses;
}

SocketAddress SocketAddress::from_ipv4(std::uint32_t address, std::uint16_t port) {
    sockaddr_in wanted{};
    wanted.sin_family = AF_INET;
    wanted.sin_addr.s_addr = htonl(address);
    wanted.sin_port = htons(port);
#ifdef __APPLE__
    wanted.sin_len = sizeof(wanted);
#endif
    return filled_by([&](sockaddr* storage, socklen_t* size) {
        std::memcpy(storage, &wanted, sizeof(wanted));
        *size = sizeof(wanted);
    });
}

std::optional<std::uint32_t> SocketAddress::ipv4() const {
    if (family() != AF_INET) {
        return std::nullopt;
    }
    sockaddr_in address{};
    std::memcpy(&address, &storage_, sizeof(address));
    return ntohl(address.sin_addr.s_addr);
}

std::string SocketAddress::host() const {
    char text[NI_MAXHOST] = {};
    const auto error = getnameinfo(data(), size_, text, sizeof(text), nullptr, 0, NI_NUMERICHOST);
    return error == 0 ? std::string{text} : std::string{};
}

bool SocketAddress::is_same_host(const SocketAddress& other) const {
    if (family() != other.family()) {
        return false;
    }
    if (family() == AF_INET) {
        return ipv4() == other.ipv4();
    }
    const auto mine = ipv6_of(storage_);
    const auto theirs = ipv6_of(other.storage_);
#ifdef _WIN32
    return IN6_ADDR_EQUAL(&mine, &theirs) != 0;
#else
    return IN6_ARE_ADDR_EQUAL(&mine, &theirs);
#endif
}

bool SocketAddress::is_loopback() const {
    if (const auto address = ipv4()) {
        return *address >> 24U == 127;
    }
    const auto address = ipv6_of(storage_);
    return family() == AF_INET6 && IN6_IS_ADDR_LOOPBACK(&address);
}

bool SocketAddress::is_private() const {
    if (is_loopback()) {
        return true;
    }
    if (const auto address = ipv4()) {
        return *address >> 24U == 10 || *address >> 20U == 0xAC1 || *address >> 16U == 0xC0A8 ||
               *address >> 16U == 0xA9FE;
    }
    const auto address = ipv6_of(storage_);
    return family() == AF_INET6 &&
           (IN6_IS_ADDR_LINKLOCAL(&address) || (address.s6_addr[0] & 0xFEU) == 0xFC);
}

std::uint16_t SocketAddress::port() const {
    auto copy = storage_;
    return ntohs(port_of(copy));
}

SocketAddress SocketAddress::with_port(std::uint16_t port) const {
    auto changed = *this;
    port_of(changed.storage_) = htons(port);
    return changed;
}

}  // namespace vw::net
