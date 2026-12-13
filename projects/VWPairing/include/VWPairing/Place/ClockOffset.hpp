#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <span>

namespace vw::pairing {

/// How far the glasses' clock is ahead of the phone's, from questions and answers over a
/// network that takes a different time for each. All times are in seconds.
class ClockOffset {
public:
    struct Exchange {
        /// On the phone's clock.
        double asked;
        double answered;
        /// On the glasses' clock, when they answered.
        double glasses;
    };

    /// Only the quickest of the last exchanges counts, as it leaves the least to guess.
    void add(const Exchange& exchange) {
        if (exchange.answered < exchange.asked) {
            return;
        }
        last_[next_] = exchange;
        next_ = (next_ + 1) % last_.size();
        count_ = std::min(count_ + 1, last_.size());
        const auto quickest = std::ranges::min(std::span{last_}.first(count_), {}, &round_trip);
        ahead_ = quickest.glasses - (quickest.asked + quickest.answered) / 2;
        error_ = round_trip(quickest) / 2;
    }

    /// Empty before the first exchange.
    [[nodiscard]] std::optional<double> to_glasses(double on_phone) const {
        return count_ == 0 ? std::nullopt : std::optional{on_phone + ahead_};
    }
    /// It cannot be further off than this, whichever way took how long.
    [[nodiscard]] double error() const { return error_; }

private:
    [[nodiscard]] static double round_trip(const Exchange& exchange) {
        return exchange.answered - exchange.asked;
    }

    /// Few enough that the clocks have not drifted apart since the oldest.
    std::array<Exchange, 16> last_{};
    std::size_t next_ = 0;
    std::size_t count_ = 0;
    double ahead_ = 0.0;
    double error_ = 0.0;
};

}  // namespace vw::pairing
