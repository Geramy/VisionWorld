#include <VWClientCore/Menu/HoldToOpen.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {

HoldToOpen::Hold HoldToOpen::read(const HeldPinches& hands, float seconds) {
    const auto& pinch = hands.other;
    if (pinch && pinch->number != start_.number) {
        begin(*pinch);
    } else if (pinch) {
        // A frame that comes late must not fill the ring at once.
        constexpr float kLongestFrame = 0.05F;
        held_seconds_ += std::min(seconds, kLongestFrame);
    }
    const bool is_still = pinch && std::hypot(pinch->x - start_.x, pinch->y - start_.y,
                                              pinch->z - start_.z) <= kStillMetres;
    is_over_ = is_over_ || !is_still || hands.walking;
    if (is_over_) {
        return {};
    }
    is_over_ = held_seconds_ >= kHoldSeconds;
    const auto progress = (held_seconds_ - kQuietSeconds) / (kHoldSeconds - kQuietSeconds);
    return {std::clamp(progress, 0.0F, 1.0F), is_over_};
}

void HoldToOpen::begin(const Pinch& pinch) {
    start_ = pinch;
    held_seconds_ = 0.0F;
    is_over_ = false;
}

}  // namespace vw::client
