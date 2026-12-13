#pragma once

#include <VWBot/Link/LinkQuality.hpp>
#include <VWShared/Core/TickClock.hpp>

#include <cstdint>
#include <optional>
#include <random>

namespace vw::bot {

/// One direction of a bad connection: decides when things arrive. The same seed and the
/// same use give the same answers on every system.
class BadLink {
public:
    BadLink(const LinkQuality& quality, std::uint32_t seed, TimePoint start)
        : quality_(quality), breaks_at_(start + quality.break_after), random_(seed) {}

    /// When a datagram sent now arrives. Empty when it never does.
    [[nodiscard]] std::optional<TimePoint> datagram_arrives(TimePoint now);

    /// When part of a stream sent now arrives. It is never lost and never overtakes what
    /// went before, but waits for what has to be sent again.
    [[nodiscard]] TimePoint stream_arrives(TimePoint now);

private:
    /// As systems wait for an answer at least this long before they send again.
    static constexpr std::chrono::milliseconds kShortestResend{200};

    /// From 0 to below 1. The standard distributions differ between systems.
    [[nodiscard]] double chance();
    [[nodiscard]] bool loses_one();
    [[nodiscard]] std::chrono::microseconds travel_time();
    /// The end of the break, when it is on.
    [[nodiscard]] std::optional<TimePoint> broken_until(TimePoint now) const;

    LinkQuality quality_;
    TimePoint breaks_at_;
    std::mt19937 random_;
    bool is_losing_ = false;
    TimePoint last_of_stream_{};
};

}  // namespace vw::bot
