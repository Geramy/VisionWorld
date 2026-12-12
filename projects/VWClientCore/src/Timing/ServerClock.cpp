#include <VWClientCore/Timing/ServerClock.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>

namespace vw::client {

void ServerClock::heard_tick(std::uint32_t tick, std::uint16_t tick_rate_hz, TimePoint now) {
    const auto is_first = tick_rate_hz_ == 0.0;
    tick_rate_hz_ = tick_rate_hz;
    if (!start_) {
        start_ = now;
    }
    const auto seconds = seconds_since_start(now);
    lag_.add(seconds - static_cast<double>(tick) / tick_rate_hz_, seconds);
    if (is_first) {
        lead_ = measured_lead();
        first_heard_at_ = seconds;
    } else {
        lead_ += (measured_lead() - lead_) *
                 (1.0 - std::exp((corrected_at_ - seconds) / correction_seconds(seconds)));
    }
    corrected_at_ = seconds;
}

void ServerClock::sent_move(std::uint32_t sequence, TimePoint now) {
    if (!start_) {
        start_ = now;
    }
    sent_.push_back({sequence, seconds_since_start(now)});
    if (sent_.size() > kMaxMovesOnTheirWay) {
        sent_.pop_front();
    }
}

void ServerClock::heard_move(std::uint32_t sequence, TimePoint now) {
    const auto seconds = seconds_since_start(now);
    // The difference stays correct when the counter wraps around.
    while (!sent_.empty() && static_cast<std::int32_t>(sequence - sent_.front().sequence) >= 0) {
        if (sent_.front().sequence == sequence) {
            round_trip_.add(seconds - sent_.front().at_seconds, seconds);
        }
        sent_.pop_front();
    }
}

std::optional<double> ServerClock::tick_at(TimePoint now) const {
    if (tick_rate_hz_ == 0.0) {
        return std::nullopt;
    }
    return (seconds_since_start(now) + lead_) * tick_rate_hz_;
}

double ServerClock::seconds_since_start(TimePoint now) const {
    return start_ ? std::chrono::duration<double>(now - *start_).count() : 0.0;
}

double ServerClock::correction_seconds(double now_seconds) const {
    constexpr auto kShortest = 0.01;
    return std::clamp((now_seconds - first_heard_at_) * kShareOfAge, kShortest, kCorrectionSeconds);
}

double ServerClock::measured_lead() const {
    const auto one_way = round_trip_.is_empty() ? 0.0 : round_trip_.value() / 2.0;
    return one_way - lag_.value();
}

}  // namespace vw::client
