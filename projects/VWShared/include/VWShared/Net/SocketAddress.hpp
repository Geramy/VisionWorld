#pragma once

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <sys/socket.h>
#endif

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace vw::net {

/// An IPv4 or IPv6 address with a port, as the system calls take it.
class SocketAddress {
public:
    /// Every address of `name`, best first and never empty. Takes host names and
    /// numeric addresses. Throws std::runtime_error when there is none.
    [[nodiscard]] static std::vector<SocketAddress> resolve(const std::string& name,
                                                            std::uint16_t port);

    /// `address` is in host byte order.
    [[nodiscard]] static SocketAddress from_ipv4(std::uint32_t address, std::uint16_t port);

    /// Has `fill(sockaddr*, socklen_t*)`, such as a call to accept, write the address.
    template <typename Fill>
    [[nodiscard]] static SocketAddress filled_by(Fill&& fill) {
        SocketAddress address;
        fill(reinterpret_cast<sockaddr*>(&address.storage_), &address.size_);
        return address;
    }

    [[nodiscard]] const sockaddr* data() const {
        return reinterpret_cast<const sockaddr*>(&storage_);
    }
    [[nodiscard]] socklen_t size() const { return size_; }
    [[nodiscard]] int family() const { return storage_.ss_family; }

    [[nodiscard]] std::uint16_t port() const;
    /// In host byte order. Nothing for an IPv6 address.
    [[nodiscard]] std::optional<std::uint32_t> ipv4() const;
    /// The numeric address without the port.
    [[nodiscard]] std::string host() const;
    /// Faster than comparing host(). The ports may differ.
    [[nodiscard]] bool is_same_host(const SocketAddress& other) const;
    /// True for this machine itself.
    [[nodiscard]] bool is_loopback() const;
    /// True for this machine and for addresses that the internet does not know, as in a home.
    [[nodiscard]] bool is_private() const;
    [[nodiscard]] SocketAddress with_port(std::uint16_t port) const;

private:
    SocketAddress() = default;

    sockaddr_storage storage_{};
    socklen_t size_ = sizeof(storage_);
};

}  // namespace vw::net
