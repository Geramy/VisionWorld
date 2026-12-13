#include <VWClientCore/Options/HoldStill.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {

bool HoldStill::update(const std::optional<Pinch>& pinch, bool is_walking, float seconds) {
    if (!pinch || pinch->number == over_) {
        pinch_.reset();
        return false;
    }
    if (is_walking) {
        over_ = pinch->number;
        pinch_.reset();
        return false;
    }
    if (!pinch_ || pinch_->number != pinch->number) {
        pinch_ = pinch;
        held_seconds_ = 0.0F;
        return false;
    }
    // A hand that moves farther drags.
    constexpr float kStillMetres = 0.04F;
    if (std::hypot(pinch->x - pinch_->x, pinch->y - pinch_->y, pinch->z - pinch_->z) > kStillMetres) {
        over_ = pinch->number;
        pinch_.reset();
        return false;
    }
    // A frame that comes late must not fill the ring at once.
    constexpr float kLongestFrame = 0.05F;
    held_seconds_ += std::min(seconds, kLongestFrame);
    if (held_seconds_ < kHoldSeconds) {
        return false;
    }
    over_ = pinch->number;
    return true;
}

}  // namespace vw::client
