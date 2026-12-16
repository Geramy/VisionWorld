#include <VWShared/Net/UdpSocket.hpp>

#ifdef _WIN32
#include <winsock2.h>
#else
#include <poll.h>
#endif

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

UdpSocket::UdpSocket(Socket socket)
    : socket_(std::move(socket)),
      outbox_([descriptor = socket_.descriptor()](DatagramBatch& batch) { batch.send(descriptor); }) {
    socket_.set_option(SOL_SOCKET, SO_RCVBUF, kBufferBytes);
    socket_.set_option(SOL_SOCKET, SO_SNDBUF, kBufferBytes);
}

void UdpSocket::send(const SocketAddress& to, ByteView datagram) {
#ifdef _WIN32
    while (::sendto(static_cast<SOCKET>(socket_.descriptor()),
                    reinterpret_cast<const char*>(datagram.data()),
                    static_cast<int>(datagram.size()), 0, to.data(), to.size()) < 0 &&
           WSAGetLastError() == WSAEINTR) {
    }
#else
    while (::sendto(socket_.descriptor(), datagram.data(), datagram.size(), 0, to.data(),
                    to.size()) < 0 &&
           errno == EINTR) {
    }
#endif
}

void UdpSocket::wait(std::chrono::milliseconds timeout) const {
    socket_.wait_for(POLLIN, timeout);
}

}  // namespace vw::net
