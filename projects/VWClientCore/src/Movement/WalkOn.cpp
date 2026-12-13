#include <VWClientCore/Movement/WalkOn.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {

WalkInput WalkOn::update(const WalkInput& asked, bool is_pinching, float onward, float seconds) {
    const bool lets_go = was_pinching_ && !is_pinching;
    if (lets_go && onward_ >= kFlickMetresPerSecond) {
        begin();
    } else if (is_pinching) {
        stop();
    }
    asked_ = asked;
    onward_ = onward;
    was_pinching_ = is_pinching;

    stopping_seconds_ += is_stopping_ ? seconds : 0.0F;
    const auto left = std::max(1.0F - stopping_seconds_ / kStopSeconds, 0.0F);
    const auto share = share_ * left * left * (3.0F - 2.0F * left);
    if (left <= 0.0F) {
        share_ = 0.0F;
    }
    if (share <= std::hypot(asked.right, asked.forward)) {
        return asked;
    }
    auto input = asked;
    input.right = right_ * share;
    input.forward = forward_ * share;
    input.run = 0.0F;
    return input;
}

void WalkOn::notice_speed(float metres_per_second, float seconds) {
    constexpr float kHardlyMoving = 0.15F;
    constexpr float kBlockedSeconds = 0.5F;
    const bool is_blocked = is_on() && metres_per_second < kHardlyMoving;
    blocked_seconds_ = is_blocked ? blocked_seconds_ + seconds : 0.0F;
    if (blocked_seconds_ >= kBlockedSeconds) {
        stop();
    }
}

void WalkOn::begin() {
    const auto share = std::hypot(asked_.right, asked_.forward);
    if (share <= 0.0F) {
        return;
    }
    right_ = asked_.right / share;
    forward_ = asked_.forward / share;
    share_ = std::clamp(share, kSlowest, 1.0F);
    is_stopping_ = false;
    stopping_seconds_ = 0.0F;
}

}  // namespace vw::client
