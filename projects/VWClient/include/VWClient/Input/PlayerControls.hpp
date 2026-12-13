#pragma once

#include <VWClient/Input/FocusWatch.hpp>
#include <VWClient/Input/HandReader.hpp>
#include <VWClient/Input/HandTracker.hpp>
#include <VWClient/Input/HeadTracker.hpp>
#include <VWClient/Land/WorldGround.hpp>
#include <VWClientCore/Jump/JumpControls.hpp>
#include <VWClientCore/Movement/GoalMark.hpp>
#include <VWClientCore/Movement/HeldWalk.hpp>
#include <VWClientCore/Movement/PinchControls.hpp>
#include <VWClientCore/Movement/StickControls.hpp>
#include <VWClientCore/Movement/WalkAim.hpp>
#include <VWClientCore/Movement/WalkOn.hpp>
#include <VWClientCore/Movement/WalkingHand.hpp>

#include <cstdint>
#include <optional>

namespace vw::client {

/// What the player asks for, from whichever of hands and game controller they use.
class PlayerControls {
public:
    /// `hands` and `head` must outlive this.
    PlayerControls(HandReader& hands, const HeadTracker& head);

    using Aim = WalkAim<WorldGround>;
    /// `stance` is in the player's room.
    [[nodiscard]] WalkInput read(const PlayerStance& stance, const Aim& aim, float seconds);

    /// The pinch that walked in the last read(), if any.
    [[nodiscard]] const std::optional<std::uint32_t>& walking_pinch() const {
        return walking_pinch_;
    }
    /// Marks where they walk to. Null when there is nothing to mark.
    [[nodiscard]] LandBorders::Steps goal_mark(const WorldGround& ground) {
        return goal_mark_.at(held_walk_.destination(), ground);
    }

    /// What the last read() saw of the player's body.
    [[nodiscard]] const BodyHeights& body() const { return body_; }

    [[nodiscard]] HandTracker& hand_tracker() { return hand_tracker_; }

    /// While paused the player does not move, whatever their hands do. What they hold
    /// at that moment does not count afterwards either.
    void set_paused(bool is_paused);

    /// Stops those who walk by themselves when something blocks the way.
    void notice_speed(float metres_per_second, float seconds) {
        held_walk_.notice_speed(metres_per_second, seconds);
        walk_on_.notice_speed(metres_per_second, seconds);
    }
    /// Nobody walks on while they are busy elsewhere, or when the headset has lost them.
    void notice_absence(double now);
    void stop_walking_on() {
        walk_on_.stop();
        held_walk_.give_way();
    }

private:
    [[nodiscard]] WalkInput read_hands(const PlayerStance& stance, const Aim& aim, float seconds);
    /// For those who steer by moving the hand.
    [[nodiscard]] WalkInput read_push(const PlayerStance& stance, float seconds);
    [[nodiscard]] JumpInput read_jump(bool is_pinching);
    /// Tells the reader of pinches whose hand is where.
    void notice_hands();

    HandReader& hands_;
    const HeadTracker& head_;
    HandTracker hand_tracker_;
    FocusWatch focus_;
    bool is_paused_ = false;
    WalkingHand walking_hand_;
    PinchControls pinches_;
    std::optional<Pinch> hand_;
    std::optional<std::uint32_t> walking_pinch_;
    HeldWalk held_walk_;
    GoalMark goal_mark_;
    WalkOn walk_on_;
    StickControls sticks_;
    JumpControls jumps_;
    BodyHeights body_;
};

}  // namespace vw::client
