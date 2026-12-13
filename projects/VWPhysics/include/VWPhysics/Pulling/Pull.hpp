#pragma once

#include <VWPhysics/Bodies/Body.hpp>
#include <VWPhysics/Core/Real3.hpp>
#include <VWPhysics/Core/Turn.hpp>
#include <VWShared/Globe/Place.hpp>

namespace vw::physics {

/// Draws a free thing to where somebody wants it, as a hand does: softly, and never harder
/// than it can. So a wall holds it back, and what is too heavy stays on the ground. It lasts
/// for one step.
struct Pull {
    /// Where its middle should be and how it should be turned after the step.
    globe::Place place;
    Turn turn;
    /// How the hand itself moves. Whoever lets go throws with that.
    Real3 speed{};
    Real3 spin{};

    float most_newtons = 250.0F;
    float most_newton_metres = 20.0F;
    /// How quickly it follows: so many times a second it would swing without any damping.
    float hertz = 8.0F;

    [[nodiscard]] bool is_valid() const;
    /// What it adds to the motion during the step. What `others` take away, as gravity does,
    /// is held against, and counts as a part of the strength.
    [[nodiscard]] Gain gain(const Body& body, const Stand& stand, const Flight& flight,
                            const Gain& others, float seconds) const;
};

}  // namespace vw::physics
