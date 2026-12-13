#pragma once

#include <ARKit/ARKit.h>

#include <VWClientCore/Body/BodyUnderHead.hpp>
#include <VWClientCore/Jump/JumpControls.hpp>

namespace vw::client {

/// Sees the player's hands, if they allow it. The system asks them the first time. Pinches need no permission and come through HandReader.
class HandTracker {
public:
    HandTracker() = default;
    ~HandTracker();

    HandTracker(const HandTracker&) = delete;
    HandTracker& operator=(const HandTracker&) = delete;

    /// Does nothing when called again.
    void start();
    /// False before the player has allowed it, and where no cameras see hands.
    [[nodiscard]] bool is_running() const;

    /// Fills in the hands. Leaves out a hand that cannot be seen.
    void read(BodyHeights& body);

    /// Where they will be at that moment, in seconds, in the player's room. Leaves out a hand
    /// that cannot be seen.
    [[nodiscard]] BodyUnderHead::Hands at(double moment);

private:
    bool was_started_ = false;
    /// Apart from the head's, which must go on when the player says no.
    ar_session_t session_ = nil;
    ar_hand_tracking_provider_t provider_ = nil;
    ar_hand_anchor_t left_ = nil;
    ar_hand_anchor_t right_ = nil;
    ar_hand_anchor_t soon_left_ = nil;
    ar_hand_anchor_t soon_right_ = nil;
};

}  // namespace vw::client
