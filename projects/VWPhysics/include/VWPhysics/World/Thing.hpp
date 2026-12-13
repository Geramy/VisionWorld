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
    /// It was stored while it lay still, so it begins asleep and costs nothing, whatever its
    /// speed and spin say. Something free that touches it wakes it, and so does a change of
    /// the land under it: lay the land first. What hangs in the air stays there until then.
    bool is_at_rest = false;
};

}  // namespace vw::physics
