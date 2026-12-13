#include <VWClientCore/Timing/FrameTally.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace vw::client {
namespace {

std::string in_words(const std::vector<double>& seconds) {
    constexpr double kMilliseconds = 1000.0;
    char text[96];
    std::snprintf(text, sizeof(text), "half %5.2f, 95%% %5.2f, 99%% %5.2f, worst %6.2f ms",
                  FrameTally::percentile(seconds, 0.50) * kMilliseconds,
                  FrameTally::percentile(seconds, 0.95) * kMilliseconds,
                  FrameTally::percentile(seconds, 0.99) * kMilliseconds,
                  FrameTally::percentile(seconds, 1.00) * kMilliseconds);
    return text;
}

}  // namespace

void FrameTally::add_frame(double shown_at, double cpu_seconds) {
    if (!is_paused_) {
        gaps_.push_back(shown_at - last_shown_at_);
    }
    is_paused_ = false;
    last_shown_at_ = shown_at;
    cpu_.push_back(cpu_seconds);
}

void FrameTally::add_gpu(double seconds, double spare_seconds) {
    gpu_.push_back(seconds);
    spare_.push_back(spare_seconds);
}

std::size_t FrameTally::late_count() const {
    return static_cast<std::size_t>(std::ranges::count_if(spare_, [](double spare) { return spare < 0.0; }));
}

double FrameTally::refresh_hz() const {
    const auto gap = usual_gap();
    return gap > 0.0 ? 1.0 / gap : 0.0;
}

std::size_t FrameTally::missed_count() const {
    const auto usual = usual_gap();
    std::size_t missed = 0;
    for (const auto gap : gaps_) {
        const auto periods = usual > 0.0 ? std::lround(gap / usual) : 1;
        missed += static_cast<std::size_t>(std::max(periods - 1, 0L));
    }
    return missed;
}

std::string FrameTally::summary() const {
    char text[96];
    std::snprintf(text, sizeof(text), "%5.1f Hz, %4zu frames, %3zu missed, %3zu late, %3zu of them after their moment",
                  refresh_hz(), frame_count(), missed_count(), late_count(), unseen_count());
    return std::string{text} + " | CPU " + in_words(cpu_) + " | GPU " + in_words(gpu_);
}

double FrameTally::percentile(std::vector<double> values, double share) {
    if (values.empty()) {
        return 0.0;
    }
    const auto last = static_cast<double>(values.size() - 1);
    const auto place = static_cast<std::ptrdiff_t>(std::ceil(last * share));
    std::ranges::nth_element(values, values.begin() + place);
    return values[static_cast<std::size_t>(place)];
}

}  // namespace vw::client
