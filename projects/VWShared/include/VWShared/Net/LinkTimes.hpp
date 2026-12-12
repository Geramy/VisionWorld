#pragma once

#include <chrono>

namespace vw::net {

/// How patient a SocketTransport is. Shorter times are for tests.
struct LinkTimes {
    /// How often a client shows that it is still there.
    std::chrono::milliseconds keep_alive_interval{1'000};
    /// A peer that sent no datagram for this long is gone.
    std::chrono::milliseconds silence_limit{10'000};
    /// How long a new connection may take to show its ticket.
    std::chrono::milliseconds joining_limit{5'000};
};

}  // namespace vw::net
