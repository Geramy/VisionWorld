#include <VWClientCore/Movement/PinchTracker.hpp>

namespace vw::client {

const HeldPinches& PinchTracker::update(const PinchUpdate& update) {
    const bool is_walking = walks(update);
    auto& pinch = is_walking ? held_.walking : held_.other;
    auto& source = is_walking ? walking_ : other_;
    auto& other_pinch = is_walking ? held_.other : held_.walking;
    const auto& other_source = is_walking ? other_ : walking_;

    if (update.is_held) {
        if (!pinch || source.id != update.id) {
            pinch = Pinch{.number = ++count_, .ray = update.ray};
        }
        pinch->x = update.x;
        pinch->y = update.y;
        pinch->z = update.z;
        pinch->ray_now = update.ray;
        source = {update.id, update.seconds};
    } else if (source.id == update.id) {
        pinch.reset();
    }
    if (other_pinch && update.seconds - other_source.heard_at > kSilentSeconds) {
        other_pinch.reset();
    }
    return held_;
}

const HeldPinches& PinchTracker::walk_with(Hand hand) {
    walking_hand_ = hand;
    held_ = {};
    return held_;
}

bool PinchTracker::walks(const PinchUpdate& update) const {
    if (held_.walking && walking_.id == update.id) {
        return true;
    }
    if (held_.other && other_.id == update.id) {
        return false;
    }
    // The simulator has no hands. There the first pinch walks and a second is the other.
    return update.hand == Hand::Unknown ? !held_.walking : update.hand == walking_hand_;
}

}  // namespace vw::client
