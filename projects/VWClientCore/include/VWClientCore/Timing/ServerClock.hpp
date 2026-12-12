#pragma once

#include <VWClientCore/Timing/RecentMinimum.hpp>
#include <VWShared/Core/TickClock.hpp>

#include <cstdint>
#include <deque>
#include <optional>

namespace vw::client {

/// What time it is on the server right now, in its ticks. Nearly all players agree
/// on it, however slow their connections are. It settles within about a second, and
/// from then on it never jumps.
class ServerClock {
public:
    /// The server's time when a datagram left it.
    void heard_tick(std::uint32_t tick, std::uint16_t tick_rate_hz, TimePoint now);

    /// Together these measure how long a move takes to the server. `tick` is when the
    /// server had it, which holds however late this program reads the answer.
    void sent_move(std::uint32_t sequence, TimePoint now);
    void heard_move(std::uint32_t sequence, std::uint32_t tick, TimePoint now);

    /// Empty before the first tick was heard.
    [[nodiscard]] std::optional<double> tick_at(TimePoint now) const;

private:
    struct SentMove {
        std::uint32_t sequence;
        double at_seconds;
    };

    /// Seconds to make up most of an error, so slowly that nobody sees it.
    static constexpr double kCorrectionSeconds = 2.0;
    /// A new clock corrects itself sooner, in this share of its age. The first
    /// datagrams often waited longer than those that follow.
    static constexpr double kShareOfAge = 0.2;
    static constexpr std::size_t kMaxMovesOnTheirWay = 256;

    [[nodiscard]] double seconds_since_start(TimePoint now) const;
    /// How far the server is ahead of this clock, as the last datagrams tell.
    [[nodiscard]] double measured_lead() const;
    [[nodiscard]] double correction_seconds(double now_seconds) const;

    std::optional<TimePoint> start_;
    double tick_rate_hz_ = 0.0;
    /// How far the server seemed behind when its datagrams arrived, and ahead when it
    /// had a move. Both hold the delay of one way, so the truth lies between them.
    RecentMinimum lag_;
    RecentMinimum advance_;
    std::deque<SentMove> sent_;
    /// The lead in use, and when it was last corrected.
    double lead_ = 0.0;
    double corrected_at_ = 0.0;
    double first_heard_at_ = 0.0;
};

}  // namespace vw::client
