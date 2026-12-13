#pragma once

#include <chrono>

namespace vw::client {

/// How long a DoorGuard waits.
struct DoorTimes {
    /// For the next step on the way in.
    std::chrono::milliseconds patience{8'000};
    /// On a slow network, where the steps before took long as well.
    std::chrono::milliseconds most_patience{15'000};
    /// After the whole app stood still, which closes most of what was open.
    std::chrono::milliseconds after_standstill{3'000};
    /// Not looked at for so long, the app stood still.
    std::chrono::milliseconds standstill{2'000};
};

}  // namespace vw::client
