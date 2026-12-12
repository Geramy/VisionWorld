#include <VWNexusNet/Keeper/LocalTalk.hpp>

#include <poll.h>
#include <sys/socket.h>

#include <array>
#include <algorithm>
#include <cerrno>

namespace vw::nexus {
namespace {

#ifdef MSG_NOSIGNAL
constexpr int kNoSignal = MSG_NOSIGNAL;
#else
constexpr int kNoSignal = 0;
#endif

/// Waits after a call that did nothing. False when trying again is no use.
bool may_try_again(const net::Socket& connection, short events, LocalTalk::TimePoint deadline) {
    const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(
        deadline - std::chrono::steady_clock::now());
    if ((errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) || left.count() <= 0) {
        return false;
    }
    connection.wait_for(events, left);
    return true;
}

}  // namespace

bool LocalTalk::say(const net::Socket& connection, std::string_view message, TimePoint deadline) {
    while (!message.empty()) {
        const auto sent =
            ::send(connection.descriptor(), message.data(), message.size(), kNoSignal);
        if (sent > 0) {
            message.remove_prefix(static_cast<std::size_t>(sent));
        } else if (!may_try_again(connection, POLLOUT, deadline)) {
            return false;
        }
    }
    return true;
}

std::optional<std::string> LocalTalk::hear(const net::Socket& connection, std::size_t most,
                                           TimePoint deadline) {
    std::string heard;
    std::array<char, 1024> part;
    while (heard.size() < most) {
        const auto size = ::recv(connection.descriptor(), part.data(),
                                 std::min(part.size(), most - heard.size()), 0);
        if (size == 0) {
            break;
        }
        if (size > 0) {
            heard.append(part.data(), static_cast<std::size_t>(size));
        } else if (!may_try_again(connection, POLLIN, deadline)) {
            return std::nullopt;
        }
    }
    return heard;
}

}  // namespace vw::nexus
