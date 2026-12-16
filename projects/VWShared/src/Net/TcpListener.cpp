#include <VWShared/Net/TcpListener.hpp>

#include <cerrno>
#include <system_error>

namespace vw::net {

TcpListener::TcpListener(const SocketAddress& address)
    : socket_(Socket::open(address.family(), SOCK_STREAM)) {
    // Lets a server restart while old connections fade away.
    socket_.set_option(SOL_SOCKET, SO_REUSEADDR, 1);
    socket_.bind(address);
    if (::listen(socket_.descriptor(), SOMAXCONN) != 0) {
#ifdef _WIN32
        throw std::system_error(WSAGetLastError(), std::system_category(), "cannot take connections");
#else
        throw std::system_error(errno, std::generic_category(), "cannot take connections");
#endif
    }
}

std::optional<std::pair<Socket, SocketAddress>> TcpListener::accept_socket() {
    while (true) {
        auto descriptor = -1;
        const auto from = SocketAddress::filled_by([&](sockaddr* address, socklen_t* size) {
#ifdef _WIN32
            const auto raw = ::accept(static_cast<SOCKET>(socket_.descriptor()), address, size);
            descriptor = raw == INVALID_SOCKET ? -1 : static_cast<int>(raw);
#else
            descriptor = ::accept(socket_.descriptor(), address, size);
#endif
        });
        if (descriptor >= 0) {
            return std::pair{Socket{descriptor}, from};
        }
        // Some who waited gave up again; others may still be there.
#ifdef _WIN32
        const int err = WSAGetLastError();
        if (err != WSAEINTR && err != WSAECONNABORTED) {
            return std::nullopt;
        }
#else
        if (errno != EINTR && errno != ECONNABORTED) {
            return std::nullopt;
        }
#endif
    }
}

}  // namespace vw::net
