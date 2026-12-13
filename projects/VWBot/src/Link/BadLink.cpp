#include <VWBot/Link/BadLink.hpp>

#include <algorithm>

namespace vw::bot {

std::optional<TimePoint> BadLink::datagram_arrives(TimePoint now) {
    const auto is_broken = broken_until(now).has_value();
    const auto is_lost = loses_one();
    const auto arrives_at = now + travel_time();
    return is_broken || is_lost ? std::nullopt : std::optional{arrives_at};
}

TimePoint BadLink::stream_arrives(TimePoint now) {
    const auto resend = std::max<std::chrono::milliseconds>(kShortestResend, 2 * quality_.delay);
    auto leaves_at = now;
    if (const auto ends_at = broken_until(now)) {
        leaves_at = *ends_at + resend;
    } else if (loses_one()) {
        leaves_at += resend;
    }
    last_of_stream_ = std::max(last_of_stream_, leaves_at + travel_time());
    return last_of_stream_;
}

double BadLink::chance() {
    constexpr auto kValues = 4294967296.0;
    return static_cast<double>(random_()) / kValues;
}

/// Two states, one in which everything passes and one in which nothing does.
bool BadLink::loses_one() {
    const auto ends = 1.0 / quality_.lost_in_a_row;
    const auto begins = std::min(ends * quality_.loss / (1.0 - quality_.loss), 1.0);
    is_losing_ = chance() < (is_losing_ ? 1.0 - ends : begins);
    return is_losing_;
}

std::chrono::microseconds BadLink::travel_time() {
    const std::chrono::microseconds jitter = quality_.jitter;
    return quality_.delay +
           std::chrono::microseconds{static_cast<std::int64_t>(static_cast<double>(jitter.count()) * chance())};
}

std::optional<TimePoint> BadLink::broken_until(TimePoint now) const {
    const auto ends_at = breaks_at_ + quality_.break_length;
    return now >= breaks_at_ && now < ends_at ? std::optional{ends_at} : std::nullopt;
}

}  // namespace vw::bot
