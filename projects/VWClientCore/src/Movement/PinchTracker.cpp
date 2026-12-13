#include <VWClientCore/Movement/PinchTracker.hpp>

namespace vw::client {

const HeldPinches& PinchTracker::update(const PinchUpdate& update) {
    names_hands_ = names_hands_ || update.hand != Hand::Unknown;
    learn_hand(update);
    if (has_room_for(update)) {
        const bool is_walking = walks(update);
        auto& pinch = is_walking ? held_.walking : held_.other;
        auto& source = is_walking ? walking_ : other_;
        if (update.is_held) {
            if (!pinch || source.id != update.id) {
                pinch = Pinch{.number = ++count_, .ray = update.ray, .use = use_of(update.hand)};
            }
            pinch->x = update.x;
            pinch->y = update.y;
            pinch->z = update.z;
            pinch->ray_now = update.ray;
            if (update.hand != Hand::Unknown) {
                pinch->hand = update.hand;
            }
            source = {update.id, update.seconds};
        } else if (source.id == update.id) {
            pinch.reset();
        }
    }
    drop_silent(update.seconds);
    return held_;
}

void PinchTracker::learn_hand(const PinchUpdate& update) {
    const auto is_other_than_thought = [&](const std::optional<Pinch>& pinch) {
        return pinch && pinch->hand == Hand::Unknown && update.hand != Hand::Unknown &&
               pinch->use != use_of(update.hand);
    };
    if (other_.id == update.id && is_other_than_thought(held_.other)) {
        held_.other.reset();
    }
    if (walking_.id == update.id && is_other_than_thought(held_.walking)) {
        held_.walking.reset();
    }
}

bool PinchTracker::has_room_for(const PinchUpdate& update) const {
    return update.hand != Hand::Unknown || !held_.walking || !held_.other ||
           walking_.id == update.id || other_.id == update.id;
}

void PinchTracker::drop_silent(double seconds) {
    if (held_.walking && seconds - walking_.heard_at > kSilentSeconds) {
        held_.walking.reset();
    }
    if (held_.other && seconds - other_.heard_at > kSilentSeconds) {
        held_.other.reset();
    }
}

PinchUse PinchTracker::use_of(Hand hand) const {
    if (walking_with_ == WalkingWith::None) {
        return PinchUse::Clicks;
    }
    if (walking_with_ == WalkingWith::Either || !names_hands_) {
        return PinchUse::Either;
    }
    const auto walking_hand = walking_with_ == WalkingWith::Left ? Hand::Left : Hand::Right;
    return hand == walking_hand ? PinchUse::Moves : PinchUse::Clicks;
}

bool PinchTracker::walks(const PinchUpdate& update) const {
    if (held_.walking && walking_.id == update.id) {
        return true;
    }
    if (held_.other && other_.id == update.id) {
        return false;
    }
    if (update.hand == Hand::Unknown) {
        return use_of(update.hand) == PinchUse::Either ? !held_.walking : held_.other.has_value();
    }
    return update.hand == (walking_with_ == WalkingWith::Right ? Hand::Right : Hand::Left);
}

}  // namespace vw::client
