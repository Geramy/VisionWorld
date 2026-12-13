#pragma once

#include <VWPhysics/Bodies/Body.hpp>
#include <VWPhysics/Contacts/Manifold.hpp>
#include <VWPhysics/Ground/GroundShelf.hpp>
#include <VWPhysics/Registry/Material.hpp>
#include <VWPhysics/Shapes/Hull.hpp>
#include <VWPhysics/Stages/Share.hpp>
#include <VWPhysics/Stages/StageId.hpp>

#include <cstddef>
#include <cstdint>
#include <span>

namespace vw::physics {

/// Works out how things touch the land. A unit is a thing that is free.
struct GroundContactsJob {
    static constexpr StageId kStage = StageId::GroundContacts;
    static constexpr Agreement kAgreement = Agreement::SameBytes;

    std::span<const std::uint32_t> slots;
    std::span<Body> bodies;
    std::span<const Stand> stands;
    std::span<const Flight> flights;
    std::span<const Gain> gains;
    const GroundShelf& shelf;
    std::span<const Material> materials;
    Material ground;
    Hulls hulls;
    /// GroundTouch::kMostManifolds for each row of the things.
    std::span<Manifold> manifolds;
    float seconds = 0.0F;

    [[nodiscard]] std::size_t units() const { return slots.size(); }
    void work(const Share& share) const;
};

}  // namespace vw::physics
