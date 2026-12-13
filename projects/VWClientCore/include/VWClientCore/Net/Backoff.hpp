#pragma once

#include <algorithm>
#include <chrono>

namespace vw::client {

/// How long to wait before each next try to reach the others.
class Backoff {
public:
    static constexpr std::chrono::seconds kFirst{1};
    static constexpr std::chrono::seconds kLongest{60};

    [[nodiscard]] std::chrono::seconds next() {
        const auto pause = next_;
        next_ = std::min(next_ * 2, kLongest);
        return pause;
    }

    /// After a success.
    void reset() { next_ = kFirst; }

private:
    std::chrono::seconds next_ = kFirst;
};

}  // namespace vw::client
