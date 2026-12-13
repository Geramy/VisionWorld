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

    [[nodiscard]] std::chrono::milliseconds after_visit(std::chrono::steady_clock::duration time) {
        backoff_.reset();
        return time >= kRealVisit ? std::chrono::seconds{0} : kAfterShortVisit;
    }
    [[nodiscard]] std::chrono::milliseconds after_failure() { return backoff_.next(); }
    /// The server asked to come back in a moment.
    [[nodiscard]] std::chrono::milliseconds after_busy() {
        return std::max(backoff_.next(), kAfterBusy);
    }
    /// Nothing can be reached, and the player should be back soon after that changes.
    [[nodiscard]] static std::chrono::milliseconds after_no_network() { return kAfterNoNetwork; }
    /// The app was away, or its network is another one.
    [[nodiscard]] std::chrono::milliseconds after_break() {
        backoff_.reset();
        return {};
    }

private:
    Backoff backoff_;
};

}  // namespace vw::client
