#pragma once

#include <VWPhysics/Core/Real3.hpp>
#include <VWPhysics/Core/Turn.hpp>
#include <VWPhysics/Registry/BodyKind.hpp>
#include <VWPhysics/Registry/BodyCard.hpp>
#include <VWShared/Globe/Place.hpp>

#include <optional>

namespace vw::physics {

/// A thing to put into the world.
struct Thing {
    BodyCard card{};
    /// For what was made while the world runs. Without it card.kind says what it is.
    std::optional<BodyKind> made{};
    globe::Place place{};
    Turn turn{};
    Real3 speed{};
    Real3 spin{};
};

}  // namespace vw::physics
