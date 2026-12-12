#pragma once

#include <VWClient/Input/HandReader.hpp>
#include <VWClient/Input/HandTracker.hpp>
#include <VWClient/Input/HeadTracker.hpp>
#include <VWClientCore/Jump/JumpControls.hpp>
#include <VWClientCore/Movement/PinchControls.hpp>
#include <VWClientCore/Movement/StickControls.hpp>
#include <VWClientCore/Movement/WalkingHand.hpp>

namespace vw::client {

/// What the player asks for, from whichever of hands and game controller they use.
class PlayerControls {
public:
    /// `hands` and `head` must outlive this.
    PlayerControls(HandReader& hands, const HeadTracker& head);

    /// `stance` is in the player's room.
    [[nodiscard]] WalkInput read(const PlayerStance& stance, float seconds);

    /// What the last read() saw of the player's body.
    [[nodiscard]] const BodyHeights& body() const { return body_; }

    /// While paused the player does not move, whatever their hands do. What they hold
    /// at that moment does not count afterwards either.
    void set_paused(bool is_paused);

private:
    [[nodiscard]] JumpInput read_jump(bool is_pinching);

    HandReader& hands_;
    const HeadTracker& head_;
    HandTracker hand_tracker_;
    bool is_paused_ = false;
    WalkingHand walking_hand_;
    PinchControls pinches_;
    StickControls sticks_;
    JumpControls jumps_;
    BodyHeights body_;
};

}  // namespace vw::client
