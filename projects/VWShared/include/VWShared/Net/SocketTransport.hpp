#pragma once

#include <VWShared/Net/LinkTransport.hpp>
#include <VWShared/Net/UdpSocket.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string>

namespace vw::net {

/// A LinkTransport over the system's own TCP and UDP sockets.
///
/// Nothing is encrypted and nobody proves who they are. That is the job of the
/// WireGuard tunnel, which NexusTransport of VWNexusNet plays through.
class SocketTransport : public LinkTransport<SocketTransport, UdpSocket> {
public:
    /// Waits for clients, over TCP and UDP on the same port. Port 0 picks a free
    /// one, and address "::" takes IPv4 clients too. Throws std::runtime_error
    /// when the address cannot be used.
    [[nodiscard]] static SocketTransport listen(const std::string& address, std::uint16_t port,
                                                std::size_t max_clients,
                                                const LinkTimes& times = {});

    /// Connects to a server, which is then the peer kServer. Blocks for up to `timeout`,
    /// and longer when `address` is a name that takes long to look up. Throws
    /// std::runtime_error when the server does not answer in time.
    [[nodiscard]] static SocketTransport connect(const std::string& address, std::uint16_t port,
                                                 std::chrono::milliseconds timeout,
                                                 const LinkTimes& times = {});

    [[nodiscard]] std::uint16_t port() const { return datagrams().port(); }

private:
    using LinkTransport<SocketTransport, UdpSocket>::LinkTransport;
};

}  // namespace vw::net
