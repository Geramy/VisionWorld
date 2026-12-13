#include <VWClientCore/Touch/ThumbStick.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {

WalkInput ThumbStick::read() const {
    if (!middle_) {
        return {};
    }
    const auto right = thumb_.x - middle_->x;
    const auto forward = middle_->y - thumb_.y;
    const auto distance = std::hypot(right, forward);
    if (distance <= kStillPoints) {
        return {};
    }
    const auto push = std::min((distance - kStillPoints) / (kRadiusPoints - kStillPoints), 1.0F);
    const auto beyond = (distance - kRadiusPoints) / (kRunPoints - kRadiusPoints);
    return {.right = right / distance * push,
            .forward = forward / distance * push,
            .run = std::clamp(beyond, 0.0F, 1.0F)};
}

ScreenSpot ThumbStick::knob() const {
    if (!middle_) {
        return {};
    }
    const auto right = thumb_.x - middle_->x;
    const auto down = thumb_.y - middle_->y;
    const auto shrink = std::min(1.0F, kRadiusPoints / std::max(std::hypot(right, down), 1.0F));
    return {middle_->x + right * shrink, middle_->y + down * shrink};
}

}  // namespace vw::client
