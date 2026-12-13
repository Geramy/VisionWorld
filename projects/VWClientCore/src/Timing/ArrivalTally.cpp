#include <VWClientCore/Timing/ArrivalTally.hpp>

#include <VWClientCore/Timing/FrameTally.hpp>

#include <algorithm>
#include <cstdio>
#include <numeric>
#include <ranges>

namespace vw::client {
namespace {

/// How many pictures there are of the `ticks` after `last`.
std::ptrdiff_t count_seen(std::span<const Sighting> recent, std::uint32_t last, std::int32_t ticks) {
    const auto is_seen = [&](std::int32_t after) {
        return std::ranges::find(recent, last + static_cast<std::uint32_t>(after), &Sighting::tick) !=
               recent.end();
    };
    return std::ranges::count_if(std::views::iota(1, ticks + 1), is_seen);
}

}  // namespace

void ArrivalTally::add(std::uint32_t tick, std::uint16_t tick_rate_hz, double seconds,
                       std::span<const Sighting> recent) {
    if (!last_) {
        last_ = {tick, seconds};
        lateness_.push_back(0.0);
        return;
    }
    // The difference stays correct when the counter wraps around.
    const auto ticks = static_cast<std::int32_t>(tick - last_->tick);
    if (ticks <= 0 || tick_rate_hz == 0) {
        return;
    }
    const auto gap = seconds - last_->seconds;
    missing_ += static_cast<std::size_t>(ticks - 1 - count_seen(recent, last_->tick, ticks - 1));
    lateness_.push_back(lateness_.back() + gap - static_cast<double>(ticks) / tick_rate_hz);
    gaps_.push_back(gap);
    last_ = {tick, seconds};
}

double ArrivalTally::lasted() const {
    return std::accumulate(gaps_.begin(), gaps_.end(), 0.0);
}

std::string ArrivalTally::summary() const {
    constexpr double kMilliseconds = 1000.0;
    const auto in_gaps = [this](double share) {
        return FrameTally::percentile(gaps_, share) * kMilliseconds;
    };
    const auto earliest = lateness_.empty() ? 0.0 : std::ranges::min(lateness_);
    const auto in_lateness = [&](double share) {
        return (FrameTally::percentile(lateness_, share) - earliest) * kMilliseconds;
    };
    char text[200];
    std::snprintf(text, sizeof(text),
                  "%zu pictures of others, %zu missing, apart half %.0f, 99%% %.0f, longest %.0f ms, "
                  "late half %.0f, 99%% %.0f, worst %.0f ms, %td gaps over 100 ms",
                  count(), missing_, in_gaps(0.5), in_gaps(0.99), in_gaps(1.0), in_lateness(0.5),
                  in_lateness(0.99), in_lateness(1.0),
                  std::ranges::count_if(gaps_, [](double gap) { return gap > 0.1; }));
    return text;
}

}  // namespace vw::client
