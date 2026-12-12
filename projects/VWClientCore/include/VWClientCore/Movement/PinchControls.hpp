#pragma once

#include <VWClientCore/Movement/HeldPinches.hpp>
#include <VWClientCore/Movement/WalkInput.hpp>
#include <VWClientCore/World/PlayerStance.hpp>

#include <optional>

namespace vw::client {

/// Reads a hand as if it held a stick: a pinch grabs the stick where it starts, and
/// moving the hand pushes it. The stick belongs to the player's body.
class PinchControls {
public:
    /// A push shorter than this is none.
    static constexpr float kStillMetres = 0.03F;
    static constexpr float kFullPushMetres = 0.15F;
    /// Far enough beyond a full push that nobody runs by accident.
    static constexpr float kRunFromMetres = 0.21F;
    static constexpr float kFullRunMetres = 0.30F;
    /// A hand that is held still moves about this much.
    static constexpr float kTrembleMetres = 0.004F;
    /// A push this close to straight ahead or back is meant to be straight.
    static constexpr float kStraightDegrees = 20.0F;

    /// `head` is in the player's room, like the pinch. Call it once a frame, with
    /// the time since the last one.
    [[nodiscard]] WalkInput read(const std::optional<Pinch>& pinch, const PlayerStance& head,
                                 float seconds);

private:
    struct Push {
        float right = 0.0F;
        float forward = 0.0F;
    };

    void grab(const Pinch& pinch, const PlayerStance& head);
    void carry_stick(const Pinch& pinch, const PlayerStance& head);
    void follow(const Push& push, float seconds);

    /// What the hand last reported, and where the head was then. Hands report less
    /// often than frames are drawn.
    Pinch hand_;
    PlayerStance head_;
    float silent_seconds_ = 0.0F;
    /// The stick in the player's room, and which way it faces.
    PlayerStance stick_;
    /// How the hand moved lately: as far as the head would have taken it, and how
    /// far that is. In square metres.
    float along_head_ = 0.0F;
    float with_head_ = 0.0F;
    /// In metres. First only smoothed, then without any trembling.
    Push smooth_;
    Push push_;
};

}  // namespace vw::client
