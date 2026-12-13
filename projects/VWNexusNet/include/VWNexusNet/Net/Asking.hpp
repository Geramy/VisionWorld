#pragma once

#include <chrono>
#include <functional>

namespace vw::nexus {

/// How a player asks a world server again while it stays silent, see NexusTransport::connect().
struct Asking {
    /// For the first question. Each further one gets twice the time, up to 2 s.
    std::chrono::milliseconds patience{500};
    /// Called before each further question, to make way for it. May close the tunnel's sockets.
    std::function<void()> before_again{};
};

}  // namespace vw::nexus
