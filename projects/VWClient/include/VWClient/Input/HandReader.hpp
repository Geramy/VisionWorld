#pragma once

#include <VWClientCore/Movement/HandHint.hpp>
#include <VWClientCore/Movement/HandPlaces.hpp>
#include <VWClientCore/Movement/PinchClaims.hpp>
#include <VWClientCore/Movement/PinchQueue.hpp>
#include <VWClientCore/Movement/PinchTracker.hpp>
#include <VWClientCore/Threads/LatestValue.hpp>

#include <string>

namespace vw::client {

/// Carries the player's pinches from the main thread, where the system reports
/// them, to the drawing thread.
class HandReader {
public:
    /// A pinch without a name gets that of the hand that is there.
    void pinch(PinchUpdate update, WalkingWith hand);

    /// What to tell a player whose hand nobody can name. For the main thread too.
    [[nodiscard]] std::string take_hint() { return hint_.take(); }

    /// For the drawing thread, like all that follows. Without the pinches that someone
    /// claimed.
    [[nodiscard]] const HeldPinches& held() { return claims().unclaimed(); }

    /// Once a frame, before anyone reads them: takes in what the hands did next.
    void next_frame(const HeadPose& head) {
        if (const auto news = news_.take()) {
            claims_.update(news->from_eyes(head));
        }
    }

    /// For those who want some pinches to themselves. Ask them before anyone who reads
    /// held() in the same frame.
    [[nodiscard]] PinchClaims& claims() { return claims_; }

    /// Where the hands are now.
    void notice(const HandPlaces& places) { place_news_.publish(places); }

    /// Where the hands are now, for the drawing thread. Null before the first notice.
    [[nodiscard]] const HandPlaces* places() { return place_news_.take(); }

    /// For trying things out without hands.
    void pretend(const HeldPinches& pinches) { claims_.update(pinches); }

private:
    void name(PinchUpdate& update);

    /// These are the main thread's.
    PinchTracker tracker_{WalkingWith::Left};
    HandPlaces places_;
    HandHint hint_;
    bool has_logged_names_ = false;

    PinchQueue news_;
    LatestValue<HandPlaces> place_news_;
    PinchClaims claims_;
};

}  // namespace vw::client
