#include <VWShared/Net/TcpConnection.hpp>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#endif

#include <cerrno>

namespace vw::net {
namespace {

#ifdef MSG_NOSIGNAL
constexpr int kSendFlags = MSG_NOSIGNAL;
#else
constexpr int kSendFlags = 0;
#endif

int last_error() {
#ifdef _WIN32
    return WSAGetLastError();
#else
    return errno;
#endif
}

bool is_interrupted(int error) {
#ifdef _WIN32
    return error == WSAEINTR;
#else
    return error == EINTR;
#endif
}

bool must_wait(int error) {
#ifdef _WIN32
    return error == WSAEWOULDBLOCK;
#else
    return error == EAGAIN || error == EWOULDBLOCK;
#endif
}

bool is_in_progress(int error) {
#ifdef _WIN32
    return error == WSAEWOULDBLOCK || error == WSAEINPROGRESS || error == WSAEINTR;
#else
    return error == EINPROGRESS || error == EINTR;
#endif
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
        if (!is_in_progress(last_error())) {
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
#ifdef _WIN32
        const auto count = ::send(static_cast<SOCKET>(socket_.descriptor()),
                                  reinterpret_cast<const char*>(unsent_.data() + sent),
                                  static_cast<int>(unsent_.size() - sent), kSendFlags);
#else
        const auto count = ::send(socket_.descriptor(), unsent_.data() + sent,
                                  unsent_.size() - sent, kSendFlags);
#endif
        if (count >= 0) {
            sent += static_cast<std::size_t>(count);
        } else if (const int err = last_error(); !is_interrupted(err)) {
            is_open = must_wait(err);
            break;
        }
    }
    unsent_.erase(unsent_.begin(), unsent_.begin() + static_cast<std::ptrdiff_t>(sent));
    return is_open;
}

std::optional<std::size_t> TcpConnection::receive_some(std::span<std::byte> buffer) {
    while (true) {
#ifdef _WIN32
        const auto size = ::recv(static_cast<SOCKET>(socket_.descriptor()),
                                 reinterpret_cast<char*>(buffer.data()),
                                 static_cast<int>(buffer.size()), 0);
#else
        const auto size = ::recv(socket_.descriptor(), buffer.data(), buffer.size(), 0);
#endif
        if (size > 0) {
            return static_cast<std::size_t>(size);
        }
        const int err = last_error();
        if (size < 0 && must_wait(err)) {
            return 0;
        }
        if (size == 0 || !is_interrupted(err)) {
            return std::nullopt;
        }
    }
}

void TcpConnection::wait(std::chrono::milliseconds timeout) const {
    socket_.wait_for(POLLIN, timeout);
}

}  // namespace vw::net
