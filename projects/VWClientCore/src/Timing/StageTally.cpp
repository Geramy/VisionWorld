#include <VWClientCore/Timing/StageTally.hpp>

#include <VWClientCore/Timing/FrameTally.hpp>

#include <format>

namespace vw::client {
namespace {

constexpr std::array<const char*, std::tuple_size_v<StageTimes>> kNames{
    "moving the world", "waiting for a picture to draw on", "finding the head", "own body", "drawing",
    "handing over"};
constexpr double kMilliseconds = 1000.0;

}  // namespace

void StageTally::add(const StageTimes& times) {
    for (std::size_t i = 0; i < times.size(); ++i) {
        times_[i].push_back(times[i]);
    }
}

std::string StageTally::summary() const {
    std::string text;
    for (std::size_t i = 0; i < times_.size(); ++i) {
        text += std::format("{}{} {:.2f} ms (95% {:.2f})", i == 0 ? "" : ", ", kNames[i],
                            FrameTally::percentile(times_[i], 0.5) * kMilliseconds,
                            FrameTally::percentile(times_[i], 0.95) * kMilliseconds);
    }
    return text;
}

std::string StageTally::in_words(const StageTimes& times) {
    constexpr double kWorthTelling = 0.001;
    std::string text;
    for (std::size_t i = 0; i < times.size(); ++i) {
        if (times[i] >= kWorthTelling) {
            text += std::format("{}{} {:.1f} ms", text.empty() ? "" : ", ", kNames[i], times[i] * kMilliseconds);
        }
    }
    return text;
}

}  // namespace vw::client
