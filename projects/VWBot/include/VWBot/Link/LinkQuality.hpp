#pragma once

#include <chrono>
#include <string_view>

namespace vw::bot {

/// How bad a connection is, the same in both directions.
struct LinkQuality {
    /// By name: good, fair, far, lossy, bursty or breaking. Throws std::invalid_argument.
    [[nodiscard]] static LinkQuality named(std::string_view name);

    /// One way.
    std::chrono::milliseconds delay{0};
    /// Each datagram takes up to this much longer, so some overtake others.
    std::chrono::milliseconds jitter{0};
    /// The share of datagrams that never arrive.
    double loss = 0.0;
    /// How many are lost in a row, on average.
    double lost_in_a_row = 1.0;
    /// Once, this long after the start, nothing passes for a while.
    std::chrono::milliseconds break_after{0};
    std::chrono::milliseconds break_length{0};
};

}  // namespace vw::bot
