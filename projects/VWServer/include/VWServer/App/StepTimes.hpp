#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <string>

namespace vw::server {

/// How long the steps of a world took, however many there were.
class StepTimes {
public:
    using Duration = std::chrono::steady_clock::duration;

    void add(Duration time);
    /// Such as "0.42 ms in the middle, 95 % below 0.61 ms, the longest 3.10 ms".
    [[nodiscard]] std::string text() const;

private:
    /// Everything is rounded up to one of these.
    static constexpr std::chrono::microseconds kGrain{10};

    /// So many of them were not longer, in milliseconds.
    [[nodiscard]] double within(double share) const;

    /// How many took that long, in grains. The last one holds everything longer.
    std::array<std::size_t, 5'001> counts_{};
    std::size_t count_ = 0;
    Duration longest_{};
};

}  // namespace vw::server
