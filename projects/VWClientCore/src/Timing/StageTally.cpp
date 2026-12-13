#include <VWClientCore/Timing/StageTally.hpp>

#include <VWClientCore/Timing/FrameTally.hpp>

#include <format>

namespace vw::client {
namespace {

constexpr double kMilliseconds = 1000.0;

}  // namespace

template <const auto& kNames>
void StageTally<kNames>::add(const Times& times) {
    for (std::size_t i = 0; i < times.size(); ++i) {
        times_[i].push_back(times[i]);
    }
}

template <const auto& kNames>
std::string StageTally<kNames>::summary() const {
    std::string text;
    for (std::size_t i = 0; i < times_.size(); ++i) {
        text += std::format("{}{} {:.2f} ms (95% {:.2f})", i == 0 ? "" : ", ", kNames[i],
                            FrameTally::percentile(times_[i], 0.5) * kMilliseconds,
                            FrameTally::percentile(times_[i], 0.95) * kMilliseconds);
    }
    return text;
}

template <const auto& kNames>
std::string StageTally<kNames>::in_words(const Times& times) {
    constexpr double kWorthTelling = 0.001;
    std::string text;
    for (std::size_t i = 0; i < times.size(); ++i) {
        if (times[i] >= kWorthTelling) {
            text += std::format("{}{} {:.1f} ms", text.empty() ? "" : ", ", kNames[i], times[i] * kMilliseconds);
        }
    }
    return text;
}

template class StageTally<kFrameStages>;
template class StageTally<kChipStages>;

}  // namespace vw::client
