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
        throw std::system_error(errno, std::generic_category(), "cannot take connections");
    }
}

std::optional<TcpConnection> TcpListener::accept() {
    while (true) {
        const auto descriptor = ::accept(socket_.descriptor(), nullptr, nullptr);
        if (descriptor >= 0) {
            return TcpConnection{Socket{descriptor}};
        }
        // Some who waited gave up again; others may still be there.
        if (errno != EINTR && errno != ECONNABORTED) {
            return std::nullopt;
        }
    }
}

}  // namespace vw::net
