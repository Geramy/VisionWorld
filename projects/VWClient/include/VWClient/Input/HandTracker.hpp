#pragma once

#include <ARKit/ARKit.h>

#include <VWClientCore/Jump/JumpControls.hpp>

namespace vw::client {

/// Sees how high the player's hands are, if they allow it. The system asks them the
/// first time. Pinches need no permission and come through HandReader.
class HandTracker {
public:
    HandTracker() = default;
    ~HandTracker();

    HandTracker(const HandTracker&) = delete;
    HandTracker& operator=(const HandTracker&) = delete;

    void start();

    /// Fills in the hands. Leaves out a hand that cannot be seen.
    void read(BodyHeights& body);

private:
    /// Apart from the head's, which must go on when the player says no.
    ar_session_t session_ = nil;
    ar_hand_tracking_provider_t provider_ = nil;
    ar_hand_anchor_t left_ = nil;
    ar_hand_anchor_t right_ = nil;
};

}  // namespace vw::client
