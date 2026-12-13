#include <VWClientCore/Hud/HudWake.hpp>

#include <algorithm>

namespace vw::client {
namespace {

constexpr float kRestAfterSeconds = 3.0F;
constexpr float kWakeSeconds = 0.2F;
constexpr float kFallAsleepSeconds = 0.5F;

}  // namespace

void HudWake::update(bool is_wanted, float seconds) {
    seconds_left_ = is_wanted ? kRestAfterSeconds : std::max(seconds_left_ - seconds, 0.0F);
    const bool is_awake = seconds_left_ > 0.0F;
    progress_ = std::clamp(
        progress_ + (is_awake ? seconds / kWakeSeconds : -seconds / kFallAsleepSeconds), 0.0F, 1.0F);
}

float HudWake::amount() const {
    return progress_ * progress_ * (3.0F - 2.0F * progress_);
}

}  // namespace vw::client
