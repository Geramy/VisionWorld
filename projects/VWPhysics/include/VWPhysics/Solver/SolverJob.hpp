#pragma once

#include <VWPhysics/Contacts/Manifold.hpp>
#include <VWPhysics/Solver/BodyMotion.hpp>
#include <VWPhysics/Solver/Touch.hpp>
#include <VWPhysics/Stages/Share.hpp>
#include <VWPhysics/Stages/StageId.hpp>

#include <cstddef>
#include <cstdint>
#include <span>

namespace vw::physics {

/// Keeps groups of things apart that touch. Reads masses, touches, members and groups, and
/// writes the motions of the members and the impulses in the manifolds. A unit is a group.
struct SolverJob {
    static constexpr StageId kStage = StageId::Solver;
    static constexpr Agreement kAgreement = Agreement::SameBytes;

    std::span<BodyMotion> motions;
    std::span<const BodyMass> masses;
    std::span<Manifold> manifolds;
    std::span<Manifold> ground_manifolds;
    std::span<const Touch> touches;
    /// Where the members of each group are among the motions.
    std::span<const std::uint32_t> members;
    std::span<const Group> groups;
    float seconds = 0.0F;
    int parts = 1;
    float bounce_speed = 1.0F;

    [[nodiscard]] std::size_t units() const { return groups.size(); }
    void work(const Share& share) const;
    [[nodiscard]] Manifold& manifold_of(const Touch& touch) const {
        return touch.is_with_ground ? ground_manifolds[touch.manifold] : manifolds[touch.manifold];
    }
};

}  // namespace vw::physics
