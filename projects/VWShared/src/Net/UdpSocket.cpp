#include <VWShared/Net/UdpSocket.hpp>

#include <poll.h>

#include <cerrno>

namespace vw::net {
namespace {

/// Room for a full server's datagrams while the world takes a step. Linux gives
/// less unless net.core.rmem_max allows it.
constexpr int kBufferBytes = 4 * 1024 * 1024;

}  // namespace

UdpSocket UdpSocket::towards(const SocketAddress& server) {
    return UdpSocket{Socket::open(server.family(), SOCK_DGRAM)};
}

UdpSocket UdpSocket::bound_to(const SocketAddress& address) {
    auto socket = Socket::open(address.family(), SOCK_DGRAM);
    socket.bind(address);
    return UdpSocket{std::move(socket)};
}

UdpSocket::UdpSocket(Socket socket) : socket_(std::move(socket)) {
    socket_.set_option(SOL_SOCKET, SO_RCVBUF, kBufferBytes);
    socket_.set_option(SOL_SOCKET, SO_SNDBUF, kBufferBytes);
}

void UdpSocket::send(const SocketAddress& to, ByteView datagram) {
    while (::sendto(socket_.descriptor(), datagram.data(), datagram.size(), 0, to.data(),
                    to.size()) < 0 &&
           errno == EINTR) {
    }
}

std::optional<std::size_t> UdpSocket::receive_one(std::span<std::byte> buffer, sockaddr* from,
                                                  socklen_t* length) {
    while (true) {
        const auto size =
            ::recvfrom(socket_.descriptor(), buffer.data(), buffer.size(), 0, from, length);
        if (size >= 0) {
            return static_cast<std::size_t>(size);
        }
        if (errno != EINTR) {
            return std::nullopt;
        }
    }
}

void UdpSocket::wait(std::chrono::milliseconds timeout) const {
    socket_.wait_for(POLLIN, timeout);
}

}  // namespace vw::net
