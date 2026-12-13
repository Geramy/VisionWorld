#pragma once

#include <VWShared/Core/TickClock.hpp>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <optional>

namespace vw::server {

/// The world's time, in steps since it began. Everyone's clock follows it, so it must not
/// fall behind real time: when the last step was long ago, it jumps ahead.
class WorldTicks {
public:
    explicit WorldTicks(std::uint16_t rate_hz, std::optional<TimePoint> began_at = {})
        : rate_hz_(rate_hz), started_at_(began_at) {}

    void advance(TimePoint now) {
        const auto started_at = started_at_.value_or(now);
        started_at_ = started_at;
        const auto due = (now - started_at) * rate_hz_ / std::chrono::seconds{1};
        tick_ = std::max(tick_ + 1, 1 + static_cast<std::uint32_t>(due));
    }

    [[nodiscard]] std::uint32_t now() const { return tick_; }

private:
    std::uint16_t rate_hz_;
    std::optional<TimePoint> started_at_;
    std::uint32_t tick_ = 0;
};

}  // namespace vw::server
