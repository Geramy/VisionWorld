#include <VWClientCore/Jump/HopDetector.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

/// The heels alone lift someone about this far.
constexpr float kAboveStanding = 0.05F;
constexpr float kStillRising = 0.7F;
/// Nearly -9.8, with room for arms and legs that move by themselves.
constexpr float kFlying = -6.5F;
/// Nobody stays up longer.
constexpr float kLongestHop = 1.0F;

}  // namespace

bool HopDetector::watch(double seconds, float neck_height) {
    const auto passed = static_cast<float>(std::clamp(seconds - last_seconds_, 0.0, 0.1));
    last_seconds_ = seconds;
    track_.add(seconds, neck_height);
    if (took_off_at_) {
        follow_hop(neck_height, passed);
        return false;
    }
    if (!track_.is_ready()) {
        return false;
    }
    if (standing_ && neck_height > *standing_ + kAboveStanding && track_.speed() > kStillRising &&
        track_.acceleration() < kFlying) {
        took_off_at_ = neck_height;
        hop_seconds_ = 0.0F;
        return true;
    }
    learn_standing_height(neck_height, passed);
    return false;
}

/// Follows someone who sits down or crouches only slowly, because they may crouch to
/// jump.
void HopDetector::learn_standing_height(float neck_height, float seconds) {
    constexpr float kCalm = 0.2F;
    constexpr float kUpSeconds = 0.5F;
    constexpr float kDownSeconds = 15.0F;
    if (!standing_) {
        standing_ = neck_height;
    } else if (std::abs(track_.speed()) < kCalm) {
        const auto slowness = neck_height > *standing_ ? kUpSeconds : kDownSeconds;
        *standing_ = std::lerp(*standing_, neck_height, 1.0F - std::exp(-seconds / slowness));
    }
}

void HopDetector::follow_hop(float neck_height, float seconds) {
    hop_seconds_ += seconds;
    up_ = std::max(neck_height - *took_off_at_, 0.0F);
    const bool has_landed = up_ <= 0.0F && track_.speed() < 0.0F;
    if (has_landed || hop_seconds_ > kLongestHop) {
        took_off_at_.reset();
        up_ = 0.0F;
    }
}

}  // namespace vw::client
