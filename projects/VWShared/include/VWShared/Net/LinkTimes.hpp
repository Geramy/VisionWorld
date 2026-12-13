#pragma once

#include <chrono>

namespace vw::net {

/// How patient a LinkTransport is. Shorter times are for tests.
struct LinkTimes {
    /// For a player. The server answers every sign of life, so a connection without answers
    /// is dead, also when the system reports no error.
    [[nodiscard]] static constexpr LinkTimes of_a_player() {
        LinkTimes times;
        times.keep_alive_interval = std::chrono::milliseconds{500};
        times.silence_limit = std::chrono::milliseconds{3'000};
        return times;
    }

    /// How often a client shows that it is still there.
    std::chrono::milliseconds keep_alive_interval{1'000};
    /// A client that sent no datagram for this long is gone, and so is a server that did not
    /// answer a sign of life.
    std::chrono::milliseconds silence_limit{10'000};
    /// How long a new connection may take to show its ticket.
    std::chrono::milliseconds joining_limit{5'000};
};

}  // namespace vw::net
