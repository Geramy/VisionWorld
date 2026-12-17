#include <VWShared/Net/Socket.hpp>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <unistd.h>
#endif

#include <algorithm>
#include <cerrno>
#include <system_error>
#include <utility>

namespace vw::net {
namespace {

constexpr int kNone = -1;

[[noreturn]] void fail(const char* what) {
#ifdef _WIN32
    throw std::system_error(WSAGetLastError(), std::system_category(), what);
#else
    throw std::system_error(errno, std::generic_category(), what);
#endif
}

}  // namespace

Socket Socket::open(int family, int type) {
#ifdef _WIN32
    static const bool wsa_ready = [] {
        WSADATA data{};
        return WSAStartup(MAKEWORD(2, 2), &data) == 0;
    }();
    (void)wsa_ready;
    const auto raw = ::socket(family, type, 0);
    if (raw == INVALID_SOCKET) {
        fail("cannot open a network socket");
    }
    return Socket{static_cast<int>(raw)};
#else
    const auto descriptor = ::socket(family, type, 0);
    if (descriptor == kNone) {
        fail("cannot open a network socket");
    }
    return Socket{descriptor};
#endif
}

Socket::Socket(int descriptor) : descriptor_(descriptor) {
#ifdef _WIN32
    u_long non_blocking = 1;
    ::ioctlsocket(static_cast<SOCKET>(descriptor_), FIONBIO, &non_blocking);
#else
    ::fcntl(descriptor_, F_SETFL, O_NONBLOCK);
    ::fcntl(descriptor_, F_SETFD, FD_CLOEXEC);
#ifdef SO_NOSIGPIPE
    set_option(SOL_SOCKET, SO_NOSIGPIPE, 1);
#endif
#endif
}

Socket::~Socket() {
    if (descriptor_ != kNone) {
#ifdef _WIN32
        ::closesocket(static_cast<SOCKET>(descriptor_));
#else
        ::close(descriptor_);
#endif
    }
}

Socket::Socket(Socket&& other) noexcept : descriptor_(std::exchange(other.descriptor_, kNone)) {}

Socket& Socket::operator=(Socket&& other) noexcept {
    std::swap(descriptor_, other.descriptor_);
    return *this;
}

void Socket::bind(const SocketAddress& address) {
    if (address.family() == AF_INET6) {
        // Address "::" then also takes IPv4, whatever the system's default.
        set_option(IPPROTO_IPV6, IPV6_V6ONLY, 0);
    }
    if (::bind(descriptor_, address.data(), address.size()) != 0) {
        fail("cannot use the address");
    }
}

SocketAddress Socket::local_address() const {
    return SocketAddress::filled_by([this](sockaddr* address, socklen_t* size) {
        ::getsockname(descriptor_, address, size);
    });
}

void Socket::set_option(int level, int option, int value) {
    ::setsockopt(descriptor_, level, option, reinterpret_cast<const char*>(&value), sizeof(value));
}

void Socket::wait_for(short events, std::chrono::milliseconds timeout) const {
#ifdef _WIN32
    WSAPOLLFD entry{static_cast<SOCKET>(descriptor_), events, 0};
    ::WSAPoll(&entry, 1, static_cast<INT>(std::max<std::int64_t>(timeout.count(), 0)));
#else
    pollfd entry{descriptor_, events, 0};
    ::poll(&entry, 1, static_cast<int>(std::max<std::int64_t>(timeout.count(), 0)));
#endif
}

}  // namespace vw::net
