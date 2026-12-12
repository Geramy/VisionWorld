#include "SlowGuests.hpp"

#include <poll.h>

#include <array>
#include <cerrno>
#include <chrono>

namespace vw::nexus::test {
namespace {

constexpr std::uint32_t kLoopback = 0x7F000001;
constexpr std::chrono::milliseconds kPause{50};
/// A handshake record of 512 bytes with a ClientHello of 508.
constexpr std::array<std::uint8_t, 11> kGreeting{0x16, 3, 1, 2, 0, 1, 0, 1, 0xFC, 3, 3};

/// Nobody reads this side, so anything that arrives is the end.
bool is_open(const net::Socket& guest) {
    char byte = 0;
    return ::recv(guest.descriptor(), &byte, 1, 0) < 0 && (errno == EAGAIN || errno == EWOULDBLOCK);
}

}  // namespace

SlowGuests::SlowGuests(std::uint16_t port, std::size_t count) : open_(count) {
    const auto desk = net::SocketAddress::from_ipv4(kLoopback, port);
    for (std::size_t number = 0; number < count; ++number) {
        auto& guest = guests_.emplace_back(net::Socket::open(AF_INET, SOCK_STREAM));
        static_cast<void>(::connect(guest.descriptor(), desk.data(), desk.size()));
        guest.wait_for(POLLOUT, std::chrono::seconds{1});
        static_cast<void>(::send(guest.descriptor(), kGreeting.data(), kGreeting.size(), 0));
    }
    thread_ = std::jthread{[this](const std::stop_token& stop) { dribble(stop); }};
}

void SlowGuests::dribble(const std::stop_token& stop) {
    while (!stop.stop_requested()) {
        std::erase_if(guests_, [](const auto& guest) { return !is_open(guest); });
        open_ = guests_.size();
        for (const auto& guest : guests_) {
            constexpr char kByte = 0;
#ifdef MSG_NOSIGNAL
            static_cast<void>(::send(guest.descriptor(), &kByte, 1, MSG_NOSIGNAL));
#else
            static_cast<void>(::send(guest.descriptor(), &kByte, 1, 0));
#endif
        }
        std::this_thread::sleep_for(kPause);
    }
}

}  // namespace vw::nexus::test
