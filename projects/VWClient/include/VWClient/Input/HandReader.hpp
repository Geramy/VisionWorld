#pragma once

#include <VWClientCore/Movement/PinchClaims.hpp>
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

    /// For the drawing thread, like all that follows. Without the pinches that someone
    /// claimed.
    [[nodiscard]] const HeldPinches& held() { return claims().unclaimed(); }

    /// For those who want some pinches to themselves. Ask them before anyone who reads
    /// held() in the same frame.
    [[nodiscard]] PinchClaims& claims() {
        if (const auto* news = news_.take()) {
            claims_.update(*news);
        }
        return claims_;
    }

    /// For trying things out without hands.
    void pretend(const HeldPinches& pinches) { claims_.update(pinches); }

private:
    PinchTracker tracker_;
    LatestValue<HeldPinches> news_;
    PinchClaims claims_;
};

}  // namespace vw::client
