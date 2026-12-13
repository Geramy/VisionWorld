#include <VWClientCore/Hud/HudWake.hpp>

#include <VWClientCore/Hud/HudSpots.hpp>

#include <algorithm>
#include <utility>

namespace vw::client {
namespace {

constexpr auto kDegree = HudSpots::kDegree;

/// Below the usual pitch. Two angles, so that nothing flickers between them.
constexpr float kWakingDip = 7 * kDegree;
constexpr float kRestingDip = 3.5F * kDegree;
constexpr float kRestAfterSeconds = 0.8F;
constexpr float kWakeSeconds = 0.2F;
constexpr float kFallAsleepSeconds = 0.5F;

/// Headsets are heavy, and heads hang forward.
constexpr float kLowestUsual = -12 * kDegree;
constexpr float kLearningSeconds = 8.0F;

}  // namespace

void HudWake::update(float pitch, float seconds, bool has_news) {
    const auto held = std::clamp(pitch, kLowestUsual, 0.0F);
    if (!std::exchange(has_begun_, true)) {
        usual_pitch_ = held;
    }
    const auto dip = usual_pitch_ - pitch;
    seconds_above_ = dip < kRestingDip ? seconds_above_ + seconds : 0.0F;
    is_awake_ = is_awake_ ? seconds_above_ < kRestAfterSeconds : dip > kWakingDip;
    if (dip < kWakingDip) {
        usual_pitch_ += (held - usual_pitch_) * std::min(seconds / kLearningSeconds, 1.0F);
    }
    progress_ = std::clamp(
        progress_ + (is_awake_ || has_news ? seconds / kWakeSeconds : -seconds / kFallAsleepSeconds), 0.0F, 1.0F);
}

float HudWake::amount() const {
    return progress_ * progress_ * (3.0F - 2.0F * progress_);
}

}  // namespace vw::client
