#pragma once

#include <VWPhysics/Bodies/Body.hpp>
#include <VWPhysics/Broadphase/BoundsTree.hpp>
#include <VWPhysics/Stages/Share.hpp>
#include <VWPhysics/Stages/StageId.hpp>

#include <cstddef>
#include <cstdint>
#include <span>

namespace vw::physics {

/// The box around everything that a thing can touch in this step. Says which things have
/// left the box that they have in the tree. A unit is a thing.
struct BoundsJob {
    static constexpr StageId kStage = StageId::Bounds;
    static constexpr Agreement kAgreement = Agreement::SameBytes;

    std::span<const std::uint32_t> slots;
    std::span<const Stand> stands;
    std::span<const Flight> flights;
    std::span<const Gain> gains;
    std::span<Body> bodies;
    const BoundsTree& tree;
    float seconds = 0.0F;
    /// The new box for the tree, for each unit that needs one.
    std::span<Bounds> boxes;

    [[nodiscard]] std::size_t units() const { return slots.size(); }
    void work(const Share& share) const;

    /// Only the thing as it stands, with the room at which two things count as touching.
    [[nodiscard]] static Bounds tight(const Shape& shape, const Stand& stand);
};

}  // namespace vw::physics
