#include "../Support/Voice.hpp"

#include <VWVoice/Exchange/RateChanger.hpp>

#include <gtest/gtest.h>

#include <numbers>
#include <vector>

namespace vw::voice {
namespace {

/// One second of a tone that was recorded at that rate, brought to ours in small pieces.
std::vector<float> changed_tone(double from_hz, double tone_hz) {
    std::vector<float> sound(static_cast<std::size_t>(from_hz));
    for (std::size_t i = 0; i < sound.size(); ++i) {
        sound[i] = static_cast<float>(
            std::sin(2.0 * std::numbers::pi * tone_hz * static_cast<double>(i) / from_hz));
    }
    RateChanger changer{from_hz, double{kSampleRate}};
    std::vector<float> result;
    for (std::size_t at = 0; at < sound.size(); at += 100) {
        changer.change(std::span{sound}.subspan(at, std::min<std::size_t>(100, sound.size() - at)),
                       [&](std::span<const float> piece) {
                           result.insert(result.end(), piece.begin(), piece.end());
                       });
    }
    return result;
}

TEST(RateChangerTest, KeepsHeightAndLength) {
    for (const auto rate : {16'000.0, 24'000.0, 44'100.0, 48'000.0, 96'000.0}) {
        const auto result = changed_tone(rate, 400.0);
        EXPECT_NEAR(static_cast<double>(result.size()), double{kSampleRate}, 4.0) << rate;
        EXPECT_NEAR(Voice::tone(result, 400.0), 1.0F, 0.01F) << rate;
    }
}

}  // namespace
}  // namespace vw::voice
