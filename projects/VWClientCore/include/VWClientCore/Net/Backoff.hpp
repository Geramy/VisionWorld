#pragma once

#include <algorithm>
#include <chrono>

namespace vw::client {

/// How long to wait before each next try to reach the others.
class Backoff {
public:
    static constexpr std::chrono::seconds kFirst{1};
    static constexpr std::chrono::seconds kLongest{60};

    explicit Backoff(std::chrono::seconds longest = kLongest) : longest_(longest) {}

    [[nodiscard]] std::chrono::seconds next() {
        const auto pause = next_;
        next_ = std::min(next_ * 2, longest_);
        return pause;
    }

    /// After a success.
    void reset() { next_ = kFirst; }

private:
    std::chrono::seconds longest_;
    std::chrono::seconds next_ = kFirst;
};

}  // namespace vw::client
