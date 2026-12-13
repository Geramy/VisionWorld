#pragma once

#include <VWPhysics/Core/Moving.hpp>
#include <VWPhysics/Core/Real3.hpp>
#include <VWPhysics/Core/Turn.hpp>
#include <VWShared/Globe/Place.hpp>

namespace vw::client {

/// Where a hand is in this frame, and how it moves.
struct HandPlace {
    globe::Place place;
    physics::Turn turn;
    physics::Real3 speed{};
    physics::Real3 spin{};
};

/// A thing in the own hand goes with the hand in every frame, though the world is worked out
/// only 30 times a second: only how far it hangs behind the hand comes from there.
class HeldThing {
public:
    /// The thing is where it is and turned as it is when the hand closes.
    HeldThing(const HandPlace& hand, const globe::Place& place, const physics::Turn& turn)
        : way_(hand.turn.back().apply(physics::Real3::from(place - hand.place))),
          turn_(hand.turn.back() * turn) {}

    /// Where the hand wants it.
    [[nodiscard]] globe::Place wanted_place(const HandPlace& hand) const {
        return physics::moved_on(hand.place, hand.turn.apply(way_));
    }
    [[nodiscard]] physics::Turn wanted_turn(const HandPlace& hand) const {
        return (hand.turn * turn_).normalized();
    }
    /// The middle of the thing goes around the hand when that turns.
    [[nodiscard]] physics::Real3 wanted_speed(const HandPlace& hand) const {
        return hand.speed + hand.spin.cross(hand.turn.apply(way_));
    }

    /// After each step of the world: how far the thing hangs behind the hand, from where it
    /// was wanted to where it is, and how it is turned against that.
    void hangs_behind(const physics::Real3& way, const physics::Turn& turn) {
        before_ = now_;
        now_ = {way, turn};
    }
    /// `share` of the way from the last step to the next one.
    [[nodiscard]] globe::Place shown_place(const HandPlace& hand, float share) const {
        return physics::moved_on(wanted_place(hand),
                                 before_.way * (1.0F - share) + now_.way * share);
    }
    [[nodiscard]] physics::Turn shown_turn(const HandPlace& hand, float share) const {
        const auto& a = before_.turn;
        const auto& b = now_.turn;
        const bool is_other_side = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0.0F;
        const auto late = is_other_side ? -share : share;
        const auto early = 1.0F - share;
        const auto behind = physics::Turn{a.x * early + b.x * late, a.y * early + b.y * late,
                                          a.z * early + b.z * late, a.w * early + b.w * late};
        return (behind.normalized() * wanted_turn(hand)).normalized();
    }

private:
    /// From the hand, in its own axes.
    physics::Real3 way_;
    physics::Turn turn_;
    struct Lag {
        physics::Real3 way{};
        physics::Turn turn{};
    };
    Lag before_;
    Lag now_;
};

}  // namespace vw::client
