#pragma once

#include <VWPhysics/Contacts/Manifold.hpp>
#include <VWPhysics/Solver/BodyMotion.hpp>
#include <VWPhysics/Solver/TouchOrder.hpp>
#include <VWPhysics/Stages/Seat.hpp>
#include <VWPhysics/Stages/Share.hpp>
#include <VWPhysics/Stages/StageId.hpp>

#include <cstddef>
#include <cstdint>
#include <span>

namespace vw::physics {

class GroupSolver;

/// Keeps the things of one large group apart, or of a few small ones that were sorted
/// together. Reads masses, members, touches and phases, and writes the motions of the members
/// that can be pushed and the impulses in the manifolds.
struct GroupJob {
    static constexpr StageId kStage = StageId::Solver;
    static constexpr Agreement kAgreement = Agreement::SameBytes;

    std::span<BodyMotion> motions;
    std::span<const BodyMass> masses;
    std::span<Manifold> manifolds;
    std::span<Manifold> ground_manifolds;
    /// See TouchOrder for these three.
    std::span<const std::uint32_t> members;
    std::span<const Touch> touches;
    std::span<const Phase> phases;
    float seconds = 0.0F;
    int parts = 1;
    float bounce_speed = 1.0F;
    /// Where the processor does it.
    GroupSolver& solver;

    /// It cannot be cut, but a team can do it together.
    [[nodiscard]] std::size_t units() const { return 1; }
    void work(Seat seat) const;
    [[nodiscard]] Manifold& manifold_of(const Touch& touch) const {
        return touch.is_with_ground ? ground_manifolds[touch.manifold] : manifolds[touch.manifold];
    }
};

}  // namespace vw::physics
