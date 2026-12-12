#include <VWNexusNet/Keeper/LocalSocket.hpp>

#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <stdexcept>
#include <string>
#include <system_error>

namespace vw::nexus {
namespace {

constexpr int kMaxWaiting = 16;

/// Calls `bind` or `connect` with the address of `path`.
template <typename Call>
void with_address(const net::Socket& socket, const std::filesystem::path& path, Call&& call) {
    const auto text = path.string();
    sockaddr_un address{};
    if (text.size() >= sizeof(address.sun_path)) {
        throw std::runtime_error("the name of the socket is too long: " + text);
    }
    address.sun_family = AF_UNIX;
    std::memcpy(address.sun_path, text.c_str(), text.size());
    if (call(socket.descriptor(), reinterpret_cast<const sockaddr*>(&address),
             static_cast<socklen_t>(sizeof(address))) != 0) {
        throw std::runtime_error("cannot use " + text + ": " +
                                 std::generic_category().message(errno));
    }
}

}  // namespace

net::Socket LocalSocket::listen(const std::filesystem::path& path) {
    if (std::filesystem::is_socket(path)) {
        std::filesystem::remove(path);
    }
    auto socket = net::Socket::open(AF_UNIX, SOCK_STREAM);
    with_address(socket, path, ::bind);
    // Anyone may knock. The keeper asks the system who it is.
    std::filesystem::permissions(path, std::filesystem::perms{0666});
    if (::listen(socket.descriptor(), kMaxWaiting) != 0) {
        throw std::runtime_error("cannot listen at " + path.string());
    }
    return socket;
}

net::Socket LocalSocket::connect(const std::filesystem::path& path) {
    auto socket = net::Socket::open(AF_UNIX, SOCK_STREAM);
    with_address(socket, path, ::connect);
    return socket;
}

std::optional<net::Socket> LocalSocket::accept(const net::Socket& listener) {
    const auto descriptor = ::accept(listener.descriptor(), nullptr, nullptr);
    return descriptor < 0 ? std::nullopt : std::optional<net::Socket>{std::in_place, descriptor};
}

std::optional<uid_t> LocalSocket::user_of(const net::Socket& connection) {
#ifdef __linux__
    ucred other{};
    socklen_t size = sizeof(other);
    if (::getsockopt(connection.descriptor(), SOL_SOCKET, SO_PEERCRED, &other, &size) != 0) {
        return std::nullopt;
    }
    return other.uid;
#else
    uid_t user = 0;
    gid_t group = 0;
    return ::getpeereid(connection.descriptor(), &user, &group) == 0 ? std::optional{user}
                                                                     : std::nullopt;
#endif
}

}  // namespace vw::nexus
