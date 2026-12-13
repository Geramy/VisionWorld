#pragma once

#include <VWPhysics/Contacts/Manifold.hpp>
#include <VWPhysics/Solver/ContactRow.hpp>
#include <VWPhysics/Solver/Softness.hpp>
#include <VWPhysics/Solver/Touch.hpp>

#include <array>
#include <cstddef>
#include <cstdint>

namespace vw::physics {

/// Four manifolds that share no thing which can be pushed, solved at once. Whoever shares a
/// batch with whom changes no result.
class ContactBatch {
public:
    void clear() { *this = {}; }
    void put(std::size_t lane, const Touch& touch, const Manifold& manifold,
             const BodyMotion* motions, const BodyMass* masses);

    /// Starts with what was needed in the small step before.
    void start(BodyMotion* motions) const;
    /// `per_second` is 1 / the seconds of the small step. Overlaps are pushed apart as
    /// `loose` says where both can move and as `firm` says where one cannot.
    void solve(BodyMotion* motions, float per_second, const Softness& loose,
               const Softness& firm);
    void bounce(BodyMotion* motions, float slowest);
    void take(std::size_t lane, Manifold& manifold) const;

private:
    struct Point {
        ContactRow row;
        Lanes mass{};
        Lanes gap{};
        Lanes pressed{};
        Lanes strongest{};
        /// Speed apart before the step.
        Lanes apart{};
    };

    void rub(LaneMotion& a, LaneMotion& b);

    LaneMotion::Places a_{};
    LaneMotion::Places b_{};
    std::uint32_t free_a_ = 0;
    std::uint32_t free_b_ = 0;
    std::uint32_t point_count_ = 0;
    bool has_rolling_ = false;
    LaneMask is_loose_{};
    Lanes lightness_a_{};
    Lanes lightness_b_{};
    std::array<Point, Manifold::kMostPoints> points_{};

    Lanes friction_{};
    Lanes bounce_{};
    std::array<ContactRow, 2> slides_{};
    /// The inverse of how easily the two directions along the surface give way.
    Lanes slide_mass_xx_{};
    Lanes slide_mass_xy_{};
    Lanes slide_mass_yy_{};
    std::array<Lanes, 2> slid_{};

    Lanes3 normal_;
    Lanes3 twist_a_;
    Lanes3 twist_b_;
    Lanes twist_mass_{};
    Lanes twist_arm_{};
    Lanes twisted_{};

    Lanes rolling_{};
    Lanes roll_mass_{};
    Lanes3 ease_a_[3]{};
    Lanes3 ease_b_[3]{};
    Lanes3 rolled_;
};

}  // namespace vw::physics
