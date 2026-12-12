#pragma once

#include <VWClientCore/Movement/HeldPinches.hpp>
#include <VWClientCore/Movement/WalkInput.hpp>
#include <VWClientCore/World/PlayerStance.hpp>

#include <cstdint>

namespace vw::client {

/// Reads hands as if they held sticks: a pinch grabs a stick where it starts, and
/// moving the hand pushes it. The stick belongs to the player's body. Nothing here
/// turns the player, unless they chose to turn with the other hand.
class PinchControls {
public:
    /// A hand is never quite still.
    static constexpr float kStillMetres = 0.03F;
    static constexpr float kFullPushMetres = 0.15F;
    /// A push this close to straight ahead or back is meant to be straight.
    static constexpr float kStraightDegrees = 20.0F;
    static constexpr float kMetresPerTurn = 0.08F;

    explicit PinchControls(bool turns_with_other_hand) : turns_(turns_with_other_hand) {}

    /// `head` is in the player's room, like the pinches. Call it once a frame.
    [[nodiscard]] WalkInput read(const HeldPinches& pinches, const PlayerStance& head);

private:
    struct Grip {
        /// What the hand last reported, and where the head was then. Hands report
        /// less often than frames are drawn.
        Pinch hand;
        PlayerStance head;
        /// The stick in the player's room, and which way it faces.
        PlayerStance stick;
    };

    /// How far the hand has pushed the stick, in metres.
    [[nodiscard]] static WalkInput pull(Grip& grip, const Pinch& pinch, const PlayerStance& head);
    /// Takes the stick along as far as hand and head moved as one.
    static void carry(Grip& grip, const Pinch& pinch, const PlayerStance& head);

    bool turns_;
    Grip walking_;
    Grip turning_;
    /// Where the turning hand made its last step, in metres to the right.
    float turned_at_ = 0.0F;
};

}  // namespace vw::client
