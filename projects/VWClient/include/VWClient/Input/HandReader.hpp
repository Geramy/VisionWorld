#pragma once

#include <VWClientCore/Movement/PinchTracker.hpp>
#include <VWClientCore/Threads/LatestValue.hpp>

namespace vw::client {

/// Carries the player's pinches from the main thread, where the system reports
/// them, to the drawing thread.
class HandReader {
public:
    /// Walks with the left hand unless the player chose the right.
    HandReader();

    void pinch(const PinchUpdate& update) { news_.publish(tracker_.update(update)); }

    /// For the main thread. Changes the hand that walks.
    void walk_with(Hand hand) { news_.publish(tracker_.walk_with(hand)); }

    /// For the drawing thread.
    [[nodiscard]] const HeldPinches& held() {
        if (const auto* news = news_.take()) {
            held_ = *news;
        }
        return held_;
    }

    /// For trying things out without hands.
    void pretend(const HeldPinches& pinches) { held_ = pinches; }

private:
    PinchTracker tracker_;
    LatestValue<HeldPinches> news_;
    HeldPinches held_;
};

}  // namespace vw::client
