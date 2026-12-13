#pragma once

#include <VWPhysics/Bodies/Body.hpp>
#include <VWPhysics/Broadphase/BoundsTree.hpp>
#include <VWPhysics/Broadphase/PairBook.hpp>
#include <VWPhysics/Stages/Share.hpp>
#include <VWPhysics/Stages/StageId.hpp>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <span>

namespace vw::physics {

/// Finds the pairs of everything that moved in the tree. They come in no special order, and
/// a pair of two movers comes twice. A unit is a mover.
struct NeighboursJob {
    static constexpr StageId kStage = StageId::Neighbours;
    static constexpr Agreement kAgreement = Agreement::SameBytes;

    std::span<const std::uint32_t> movers;
    std::span<const Body> bodies;
    const BoundsTree& tree;
    /// When more is counted in `used` than there is room, the stage has to run again.
    std::span<Pair> room;
    std::atomic<std::uint32_t>& used;

    [[nodiscard]] std::size_t units() const { return movers.size(); }
    void work(const Share& share) const;
};

}  // namespace vw::physics
