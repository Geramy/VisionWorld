#pragma once

#include <VWPhysics/Bodies/Body.hpp>
#include <VWPhysics/Broadphase/PairBook.hpp>
#include <VWPhysics/Contacts/Manifold.hpp>
#include <VWPhysics/Registry/Material.hpp>
#include <VWPhysics/Shapes/Hull.hpp>
#include <VWPhysics/Shapes/MeshBvh.hpp>
#include <VWPhysics/Stages/Share.hpp>
#include <VWPhysics/Stages/StageId.hpp>

#include <cstddef>
#include <cstdint>
#include <span>

namespace vw::physics {

/// Works out how pairs touch. Each unit, a pair, overwrites its own manifold.
struct PairContactsJob {
    static constexpr StageId kStage = StageId::PairContacts;
    static constexpr Agreement kAgreement = Agreement::SameBytes;

    /// Places among the pairs.
    std::span<const std::uint32_t> wanted;
    std::span<const Pair> pairs;
    std::span<const Body> bodies;
    std::span<const Stand> stands;
    std::span<const Flight> flights;
    /// By the number of the material.
    std::span<const Material> materials;
    Hulls hulls;
    std::span<Manifold> manifolds;
    float seconds = 0.0F;
    Meshes meshes{};

    [[nodiscard]] std::size_t units() const { return wanted.size(); }
    void work(const Share& share) const;
};

}  // namespace vw::physics
