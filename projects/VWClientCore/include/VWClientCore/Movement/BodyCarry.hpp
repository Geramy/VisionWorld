#pragma once

#include <VWClientCore/Movement/HeldPinches.hpp>
#include <VWClientCore/World/PlayerStance.hpp>

namespace vw::client {

/// Tells how far the player's body carried a hand. Only the head is tracked, not the
/// body. When the body turns or leans, sits down or stands up, the hand goes the way of
/// the head, at once or a moment later. When only the head moves, the hand does not.
class BodyCarry {
public:
    /// A way in the player's room, and how far the body turned meanwhile.
    struct Way {
        float x = 0.0F;
        float y = 0.0F;
        float z = 0.0F;
        float turn = 0.0F;
    };

    /// Where the head is, and how high the neck.
    struct Body {
        PlayerStance head;
        float neck_height = 0.0F;
    };

    BodyCarry() = default;
    BodyCarry(const Pinch& hand, const Body& body) : hand_(hand), body_(body) {}

    /// Call it when the hand reports something new, with the time since it last did.
    [[nodiscard]] Way update(const Pinch& hand, const Body& body, float seconds);

    /// How far the body would have taken the hand lately, in metres, back and forth.
    [[nodiscard]] float recent_metres() const { return recent_metres_; }

private:
    [[nodiscard]] Way with_body(const Body& body) const;
    /// From 0 to 1, how surely the hand goes the way of the body.
    [[nodiscard]] float sureness() const;

    Pinch hand_;
    Body body_;
    /// Where the hand went lately, and where the body would have taken it.
    Way hand_went_;
    Way body_went_;
    float recent_metres_ = 0.0F;
    float sure_ = 0.0F;
    /// The same without what counted as carried already.
    Way hand_left_;
    Way body_left_;
};

}  // namespace vw::client
