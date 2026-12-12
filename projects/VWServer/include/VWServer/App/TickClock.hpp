#pragma once

#include <chrono>
#include <cstdint>

namespace vw::server {

using TimePoint = std::chrono::steady_clock::time_point;
using Duration = std::chrono::steady_clock::duration;

/// Decides when the world takes its next fixed step.
class TickClock {
public:
    /// A server that falls further behind than this skips the lost steps instead
    /// of racing to catch up.
    static constexpr std::uint32_t kMaxStepsAtOnce = 4;

    TickClock(std::uint16_t rate_hz, TimePoint start);

    /// How many steps are due at `now`. Counts them as taken.
    [[nodiscard]] std::uint32_t take_due_steps(TimePoint now);

    [[nodiscard]] TimePoint next_step_at() const { return next_; }

private:
    Duration step_;
    TimePoint next_;
};

}  // namespace vw::server
