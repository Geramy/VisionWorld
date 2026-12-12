#pragma once

#include <VWShared/Net/Socket.hpp>
#include <VWShared/Net/TcpConnection.hpp>

#include <cstdint>
#include <optional>
#include <utility>

namespace vw::net {

/// Takes in TCP connections.
class TcpListener {
public:
    /// Throws std::system_error when the address cannot be used.
    explicit TcpListener(const SocketAddress& address);

    /// The next connection that waits, if any.
    [[nodiscard]] std::optional<TcpConnection> accept();

    /// The same, as a bare socket and where it comes from.
    [[nodiscard]] std::optional<std::pair<Socket, SocketAddress>> accept_socket();

    /// To wait for connections.
    [[nodiscard]] const Socket& socket() const { return socket_; }
    [[nodiscard]] std::uint16_t port() const { return socket_.local_address().port(); }

private:
    Socket socket_;
};

}  // namespace vw::net
