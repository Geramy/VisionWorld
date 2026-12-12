#include <VWShared/Net/TcpConnection.hpp>

#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>

#include <cerrno>

namespace vw::net {
namespace {

#ifdef MSG_NOSIGNAL
constexpr int kSendFlags = MSG_NOSIGNAL;
#else
constexpr int kSendFlags = 0;
#endif

bool must_wait(int error) {
    return error == EAGAIN || error == EWOULDBLOCK;
}

bool is_connected(const Socket& socket) {
    sockaddr_storage peer{};
    socklen_t size = sizeof(peer);
    return ::getpeername(socket.descriptor(), reinterpret_cast<sockaddr*>(&peer), &size) == 0;
}

}  // namespace

std::optional<TcpConnection> TcpConnection::open(const SocketAddress& server,
                                                 std::chrono::milliseconds timeout) {
    auto socket = Socket::open(server.family(), SOCK_STREAM);
    if (::connect(socket.descriptor(), server.data(), server.size()) != 0) {
        if (errno != EINPROGRESS && errno != EINTR) {
            return std::nullopt;
        }
        socket.wait_for(POLLOUT, timeout);
        if (!is_connected(socket)) {
            return std::nullopt;
        }
    }
    return TcpConnection{std::move(socket)};
}

TcpConnection::TcpConnection(Socket socket) : socket_(std::move(socket)) {
    socket_.set_option(IPPROTO_TCP, TCP_NODELAY, 1);
}

bool TcpConnection::queue(ByteView frame) {
    if (unsent_.size() + sizeof(FrameReader::Length) + frame.size() > kMaxUnsentBytes) {
        return false;
    }
    FrameReader::append(frame, unsent_);
    return true;
}

bool TcpConnection::flush() {
    std::size_t sent = 0;
    auto is_open = true;
    while (sent < unsent_.size()) {
        const auto count = ::send(socket_.descriptor(), unsent_.data() + sent,
                                  unsent_.size() - sent, kSendFlags);
        if (count >= 0) {
            sent += static_cast<std::size_t>(count);
        } else if (errno != EINTR) {
            is_open = must_wait(errno);
            break;
        }
    }
    unsent_.erase(unsent_.begin(), unsent_.begin() + static_cast<std::ptrdiff_t>(sent));
    return is_open;
}

std::optional<std::size_t> TcpConnection::receive_some(std::span<std::byte> buffer) {
    while (true) {
        const auto size = ::recv(socket_.descriptor(), buffer.data(), buffer.size(), 0);
        if (size > 0) {
            return static_cast<std::size_t>(size);
        }
        if (size < 0 && must_wait(errno)) {
            return 0;
        }
        if (size == 0 || errno != EINTR) {
            return std::nullopt;
        }
    }
}

void TcpConnection::wait(std::chrono::milliseconds timeout) const {
    socket_.wait_for(POLLIN, timeout);
}

}  // namespace vw::net
