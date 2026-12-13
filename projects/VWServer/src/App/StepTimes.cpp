#include <VWServer/App/StepTimes.hpp>

#include <algorithm>
#include <cstdio>

namespace vw::server {
namespace {

double milliseconds(StepTimes::Duration time) {
    return std::chrono::duration<double, std::milli>{time}.count();
}

}  // namespace

void StepTimes::add(Duration time) {
    const auto grains = static_cast<std::size_t>(std::max<Duration::rep>(time / kGrain, 0));
    ++counts_[std::min(grains, counts_.size() - 1)];
    ++count_;
    longest_ = std::max(longest_, time);
}

double StepTimes::within(double share) const {
    const auto wanted = share * static_cast<double>(count_);
    std::size_t seen = 0;
    for (std::size_t grains = 0; grains + 1 < counts_.size(); ++grains) {
        seen += counts_[grains];
        if (static_cast<double>(seen) >= wanted) {
            return std::min(milliseconds(kGrain * (grains + 1)), milliseconds(longest_));
        }
    }
    return milliseconds(longest_);
}

std::string StepTimes::text() const {
    std::array<char, 160> text{};
    std::snprintf(text.data(), text.size(), "%.2f ms in the middle, 95 %% below %.2f ms, the longest %.2f ms",
                  within(0.5), within(0.95), milliseconds(longest_));
    return text.data();
}

}  // namespace vw::server
