#pragma once

#include <VWClientCore/Timing/RecentMinimum.hpp>

namespace vw::client {

/// Decides which moment of the past to show of something that is told now and then: as
/// little ago as the news allows, so that there is nearly always something later to move
/// towards. All times are in seconds of whoever tells it.
class PlayOut {
public:
    /// With the first news.
    void start(double now);
    /// With news that is later than all before. `gap` is the time from the one before it.
    void learn(double newest, double gap, double now);

    /// Moves on by one frame, `extra` seconds later than the news needs.
    void advance(float seconds, double now, double extra = 0.0);

    [[nodiscard]] double shown_at() const { return shown_at_; }

private:
    [[nodiscard]] double wanted_delay(double extra) const;

    double shown_at_ = 0.0;
    /// Usual seconds between two pieces of news, and minus the longest delay that was
    /// needed lately.
    double usual_gap_ = 0.0;
    RecentMinimum needed_;
};

}  // namespace vw::client
