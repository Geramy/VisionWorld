#include <VWShared/Net/Socket.hpp>

#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <system_error>
#include <utility>

namespace vw::net {
namespace {

constexpr int kNone = -1;

[[noreturn]] void fail(const char* what) {
    throw std::system_error(errno, std::generic_category(), what);
}

}  // namespace

Socket Socket::open(int family, int type) {
    const auto descriptor = ::socket(family, type, 0);
    if (descriptor == kNone) {
        fail("cannot open a network socket");
    }
    return Socket{descriptor};
}

Socket::Socket(int descriptor) : descriptor_(descriptor) {
    ::fcntl(descriptor_, F_SETFL, O_NONBLOCK);
    ::fcntl(descriptor_, F_SETFD, FD_CLOEXEC);
#ifdef SO_NOSIGPIPE
    set_option(SOL_SOCKET, SO_NOSIGPIPE, 1);
#endif
}

Socket::~Socket() {
    if (descriptor_ != kNone) {
        ::close(descriptor_);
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
    ::setsockopt(descriptor_, level, option, &value, sizeof(value));
}

void Socket::wait_for(short events, std::chrono::milliseconds timeout) const {
    pollfd entry{descriptor_, events, 0};
    ::poll(&entry, 1, static_cast<int>(std::max<std::int64_t>(timeout.count(), 0)));
}

}  // namespace vw::net
