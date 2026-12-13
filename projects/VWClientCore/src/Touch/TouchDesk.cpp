#include <VWClientCore/Touch/TouchDesk.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace vw::client {

void TouchDesk::begin(std::int64_t finger, const ScreenSpot& spot, On on) {
    const auto free = std::ranges::find_if(fingers_, [](const auto& f) { return !f; });
    if (free == fingers_.end()) {
        return;
    }
    Finger next{.id = finger, .first = spot, .now = spot, .ray = eye_.through(spot)};
    if (on == On::View && walks(spot)) {
        next.role = Role::Walk;
        stick_.begin(*stick_place_, spot);
    } else {
        next.role = on == On::Thing ? Role::Thing : Role::Look;
        next.is_long = on == On::ViewForOptions;
        const bool has_right = std::ranges::any_of(fingers_, [](const auto& f) {
            return f && f->pinch != PinchState::None && f->hand == Hand::Right;
        });
        next.hand = has_right ? Hand::Left : Hand::Right;
        next.pinch = PinchState::Held;
    }
    *free = next;
}

void TouchDesk::move(std::int64_t finger, const ScreenSpot& spot) {
    auto* moved = find(finger);
    if (moved == nullptr) {
        return;
    }
    const auto before = std::exchange(moved->now, spot);
    if (moved->role == Role::Walk) {
        stick_.move(spot);
    } else if (moved->role == Role::Look) {
        eye_.drag(spot.x - before.x, spot.y - before.y);
        const auto far = std::hypot(spot.x - moved->first.x, spot.y - moved->first.y);
        if (moved->pinch == PinchState::Held && far > kStillPoints) {
            moved->pinch = PinchState::Ending;
            moved->is_long = false;
        }
    }
}

void TouchDesk::end(std::int64_t finger) {
    auto* gone = find(finger);
    if (gone == nullptr) {
        return;
    }
    if (gone->role == Role::Walk) {
        stick_.end();
    }
    gone->is_gone = true;
    if (gone->pinch == PinchState::Held) {
        gone->pinch = PinchState::Ending;
    }
}

TouchDesk::Finger* TouchDesk::find(std::int64_t id) {
    const auto found = std::ranges::find_if(
        fingers_, [&](const auto& f) { return f && f->id == id && !f->is_gone; });
    return found == fingers_.end() ? nullptr : &**found;
}

bool TouchDesk::walks(const ScreenSpot& spot) const {
    return stick_place_ && !stick_.middle() &&
           std::hypot(spot.x - stick_place_->x, spot.y - stick_place_->y) <=
               ThumbStick::kReachPoints;
}

PinchUpdate TouchDesk::pinch_of(const Finger& finger, bool is_held, double seconds) const {
    const auto now = eye_.through(finger.now);
    const auto along = [&](float from, float way) { return from + way * kPinchMetres; };
    return {.id = finger.id,
            .hand = finger.hand,
            .is_held = is_held,
            .seconds = seconds,
            .x = along(now.origin.x(), now.direction.x()),
            .y = along(now.origin.y(), now.direction.y()),
            .z = along(now.origin.z(), now.direction.z()),
            .ray = finger.ray};
}

}  // namespace vw::client
