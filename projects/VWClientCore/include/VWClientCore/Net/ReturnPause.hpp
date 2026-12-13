#pragma once

#include <VWClientCore/Net/Backoff.hpp>

#include <algorithm>
#include <chrono>

namespace vw::client {

/// How long an app waits before it goes into the world again.
class ReturnPause {
public:
    /// Somebody who played for so long goes back at once. After less something may be wrong
    /// that would end the next visit as well.
    static constexpr std::chrono::seconds kRealVisit{10};
    static constexpr std::chrono::seconds kAfterShortVisit{1};
    static constexpr std::chrono::seconds kAfterBusy{5};
    static constexpr std::chrono::milliseconds kAfterNoNetwork{500};
    /// Nobody who waits to get in should have to think of starting the app again.
    static constexpr std::chrono::seconds kLongestAfterFailure{8};
    static constexpr std::chrono::milliseconds kMorePerStuck{500};
    static constexpr std::chrono::milliseconds kLongestAfterStuck{2'000};

    [[nodiscard]] std::chrono::milliseconds after_visit(std::chrono::steady_clock::duration time) {
        reset();
        return time >= kRealVisit ? std::chrono::seconds{0} : kAfterShortVisit;
    }
    [[nodiscard]] std::chrono::milliseconds after_failure() { return failures_.next(); }
    /// The way in got stuck, which took long enough. The next one starts from nothing.
    [[nodiscard]] std::chrono::milliseconds after_stuck() {
        return std::min<std::chrono::milliseconds>(kMorePerStuck * stuck_++, kLongestAfterStuck);
    }
    /// The server asked to come back in a moment.
    [[nodiscard]] std::chrono::milliseconds after_busy() {
        return std::max(crowds_.next(), kAfterBusy);
    }
    /// Nothing can be reached, and the player should be back soon after that changes.
    [[nodiscard]] static std::chrono::milliseconds after_no_network() { return kAfterNoNetwork; }
    /// The app was away, or its network is another one.
    [[nodiscard]] std::chrono::milliseconds after_break() {
        reset();
        return {};
    }

private:
    void reset() {
        stuck_ = 0;
        failures_.reset();
        crowds_.reset();
    }

    int stuck_ = 0;
    Backoff failures_{kLongestAfterFailure};
    Backoff crowds_;
};

}  // namespace vw::client
