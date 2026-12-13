#pragma once

#include <VWPhysics/Core/Lanes.hpp>
#include <VWPhysics/Solver/LaneMotion.hpp>

namespace vw::physics {

/// What four pairs do to each other along one direction each, at one point each.
struct ContactRow {
    Lanes3 way;
    /// The arm to the point, crossed with the way.
    Lanes3 lever_a;
    Lanes3 lever_b;
    /// How an impulse of 1 changes the spin.
    Lanes3 spin_a;
    Lanes3 spin_b;

    /// How fast the two go apart along the way.
    [[nodiscard]] Lanes between(const LaneMotion& a, const LaneMotion& b) const {
        return way.dot(b.straight - a.straight) + lever_b.dot(b.round) - lever_a.dot(a.round);
    }

    void press(Lanes impulse, Lanes lightness_a, Lanes lightness_b, LaneMotion& a,
               LaneMotion& b) const {
        a.straight = a.straight - way * (impulse * lightness_a);
        a.round = a.round - spin_a * impulse;
        b.straight = b.straight + way * (impulse * lightness_b);
        b.round = b.round + spin_b * impulse;
    }
};

}  // namespace vw::physics
