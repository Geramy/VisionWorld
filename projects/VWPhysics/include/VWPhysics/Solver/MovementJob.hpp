#pragma once

#include <VWPhysics/Bodies/Body.hpp>
#include <VWPhysics/Solver/BodyMotion.hpp>
#include <VWPhysics/Stages/Share.hpp>
#include <VWPhysics/Stages/StageId.hpp>

#include <cstddef>
#include <cstdint>
#include <span>

namespace vw::physics {

/// Puts things where they went. A unit is a thing, and motion i + 1 is that of unit i.
struct MovementJob {
    static constexpr StageId kStage = StageId::Movement;
    static constexpr Agreement kAgreement = Agreement::SameBytes;

    std::span<const std::uint32_t> slots;
    std::span<const BodyMotion> motions;
    /// For each motion whether the solver has moved it. The others touched nothing and fly
    /// on their own.
    std::span<const std::uint8_t> is_solved;
    std::span<const Body> bodies;
    std::span<const Gain> gains;
    std::span<Stand> stands;
    std::span<Flight> flights;
    float seconds = 0.0F;
    float still_speed = 0.0F;
    float creep_speed = 0.0F;
    float creep_times_later = 1.0F;

    [[nodiscard]] std::size_t units() const { return slots.size(); }
    void work(const Share& share) const;
};

}  // namespace vw::physics
