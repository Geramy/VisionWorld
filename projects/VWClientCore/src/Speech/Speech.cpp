#include <VWClientCore/Speech/Speech.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <utility>

namespace vw::client {
namespace {

constexpr float kFadeInSeconds = 0.15F;
constexpr float kFadeOutSeconds = 0.6F;

}  // namespace

Speech::Speech(Remark remark) : remark_(std::move(remark)), seconds_(seconds_for(remark_.text)) {}

float Speech::opacity(TimePoint now) const {
    const auto shown = std::chrono::duration<float>(now - remark_.heard_at).count();
    return std::clamp(std::min(shown / kFadeInSeconds, (seconds_ - shown) / kFadeOutSeconds), 0.0F,
                      1.0F);
}

float Speech::seconds_for(std::string_view text) {
    constexpr float kNoticeSeconds = 2.5F;
    /// Slower than most people read, as they look at other things too.
    constexpr float kCharactersPerSecond = 12.0F;
    constexpr float kMostSeconds = 10.0F;
    const auto characters = std::ranges::count_if(
        text, [](char byte) { return (static_cast<unsigned char>(byte) & 0xC0) != 0x80; });
    return std::min(kNoticeSeconds + static_cast<float>(characters) / kCharactersPerSecond,
                    kMostSeconds);
}

void Speech::make_room(std::optional<float> lift_metres, float seconds) {
    constexpr float kSettleSeconds = 0.2F;
    const auto share =
        std::exchange(has_place_, true) ? 1.0F - std::exp(-seconds / kSettleSeconds) : 1.0F;
    lift_metres_ += (lift_metres.value_or(lift_metres_) - lift_metres_) * share;
    room_opacity_ += ((lift_metres ? 1.0F : 0.0F) - room_opacity_) * share;
}

}  // namespace vw::client
