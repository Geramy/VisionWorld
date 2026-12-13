#pragma once

#include <VWClientCore/Movement/BodyCarry.hpp>
#include <VWClientCore/Movement/GestureReach.hpp>
#include <VWClientCore/Movement/HeldPinches.hpp>
#include <VWClientCore/Movement/WalkInput.hpp>
#include <VWClientCore/World/PlayerStance.hpp>

#include <optional>

namespace vw::client {

/// Reads a hand as if it held a stick: a pinch grabs the stick where it starts, and
/// moving the hand pushes it. Up pushes forward and down pushes back, like away and
/// towards oneself, so a resting hand needs only the wrist. The stick belongs to the
/// player's body.
class PinchControls {
public:
    /// A hand that is held still moves about this much.
    static constexpr float kTrembleMetres = 0.003F;
    /// A push this close to straight ahead or back is meant to be straight.
    static constexpr float kStraightDegrees = 20.0F;

    void set_reach(const GestureReach& reach, bool may_run) {
        reach_ = reach;
        may_run_ = may_run;
    }

    /// `body` is in the player's room, like the pinch. Call it once a frame, with the
    /// time since the last one.
    [[nodiscard]] WalkInput read(const std::optional<Pinch>& pinch, const BodyCarry::Body& body,
                                 float seconds);

    /// How fast the hand last moved on the way it pushes, in metres a second.
    [[nodiscard]] float onward() const;

private:
    struct Push {
        float right = 0.0F;
        float forward = 0.0F;
    };

    /// The stick and what is known of the hand that holds it.
    struct Grip {
        Pinch hand;
        BodyCarry carry;
        float silent_seconds = 0.0F;
        /// The stick in the player's room, and which way it faces.
        PlayerStance stick;
        float stick_height = 0.0F;
        bool is_pushing = false;
        /// Where the hand was, seen from the stick, and how fast it moves.
        Push last{};
        Push per_second{};
        /// In metres. First only smoothed, then without any trembling.
        Push smooth{};
        Push push{};
    };

    void carry_stick(const Pinch& pinch, const BodyCarry::Body& body);
    [[nodiscard]] Push pushed(const Pinch& pinch) const;
    void pull_stick(const Pinch& pinch, float seconds);
    [[nodiscard]] float unsureness() const;
    [[nodiscard]] bool starts(const Push& push) const;
    void follow(const Push& push, float seconds);
    void measure_speed(const Push& push, float seconds);

    GestureReach reach_;
    bool may_run_ = false;
    Grip grip_;
};

}  // namespace vw::client
