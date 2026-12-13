#pragma once

#include <VWPhysics/Bodies/BodyTable.hpp>
#include <VWPhysics/Broadphase/BoundsTree.hpp>
#include <VWPhysics/Broadphase/PairBook.hpp>
#include <VWPhysics/Contacts/Manifold.hpp>
#include <VWPhysics/Core/Pool.hpp>
#include <VWPhysics/Ground/GroundTouch.hpp>
#include <VWPhysics/World/Sleepers.hpp>

#include <cstdint>
#include <vector>

namespace vw::physics {

/// Everything that the next step depends on, besides what the game registered: things, what
/// held them apart, and who sleeps. Flat arrays only, so that a copy is cheap.
struct WorldMemory {
    BodyTable table;
    BoundsTree tree;
    PairBook pairs;
    Pool<Manifold> manifolds;
    Pool<Manifold, GroundTouch::kMostManifolds> ground_manifolds;
    Sleepers sleepers;
    /// Everything that is led or free and does not sleep.
    std::vector<std::uint32_t> awake;
    /// Pairs of things that have just woken up.
    std::vector<Pair> returning;
};

}  // namespace vw::physics
