#include <VWClient/Input/HandReader.hpp>

#include <VWClient/Debug/StartupLog.hpp>

#include <utility>

namespace vw::client {

void HandReader::pinch(PinchUpdate update, WalkingWith hand) {
    if (hand != WalkingWith::None) {
        name(update);
    }
    tracker_.walk_with(hand);
    const auto& held = tracker_.update(update);
    hint_.update(held, hand, places_.is_tracking, update.seconds);
    news_.publish(held);
}

void HandReader::name(PinchUpdate& update) {
    if (const auto* places = place_news_.take()) {
        places_ = *places;
    }
    const bool has_name = update.hand != Hand::Unknown;
    if (!has_name) {
        update.hand = places_.hand_at(update.x, update.y, update.z);
    }
    if (!std::exchange(has_logged_names_, true)) {
        StartupLog::write(has_name ? "The system names the hand of the first pinch"
                          : update.hand != Hand::Unknown
                              ? "Hand tracking names the hand of the first pinch"
                              : "Nobody names the hand of the first pinch");
    }
}

}  // namespace vw::client
