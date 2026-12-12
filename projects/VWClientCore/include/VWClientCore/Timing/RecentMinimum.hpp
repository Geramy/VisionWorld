#pragma once

#include <algorithm>
#include <limits>

namespace vw::client {

/// The smallest of the values from the last few seconds. The fastest datagrams say
/// the most about time, as the others waited somewhere.
class RecentMinimum {
public:
    static constexpr double kWindowSeconds = 5.0;

    void add(double value, double at_seconds) {
        if (at_seconds - started_at_ >= kWindowSeconds) {
            before_ = current_;
            current_ = kNone;
            started_at_ = at_seconds;
        }
        current_ = std::min(current_, value);
    }

    [[nodiscard]] bool is_empty() const { return std::min(before_, current_) == kNone; }
    [[nodiscard]] double value() const { return std::min(before_, current_); }

private:
    static constexpr double kNone = std::numeric_limits<double>::infinity();

    double started_at_ = 0.0;
    double current_ = kNone;
    double before_ = kNone;
};

}  // namespace vw::client
