#pragma once

#include <VWClientCore/Movement/PinchClaims.hpp>
#include <VWClientCore/Movement/PinchTracker.hpp>
#include <VWClientCore/Threads/LatestValue.hpp>

namespace vw::client {

/// Carries the player's pinches from the main thread, where the system reports
/// them, to the drawing thread.
class HandReader {
public:
    void pinch(const PinchUpdate& update, WalkingWith hand) {
        tracker_.walk_with(hand);
        news_.publish(tracker_.update(update));
    }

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
    PinchTracker tracker_{WalkingWith::Left};
    LatestValue<HeldPinches> news_;
    PinchClaims claims_;
};

}  // namespace vw::client
