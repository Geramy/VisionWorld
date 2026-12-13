#pragma once

#include <VWPhysics/Core/Real3.hpp>
#include <VWPhysics/Registry/BodyCard.hpp>
#include <VWShared/Globe/Place.hpp>

#include <variant>

namespace vw::physics {

/// Two things touched that did not touch in the step before. `b` may be kGround.
struct TouchBegan {
    BodyCard a;
    BodyCard b;
};

struct TouchEnded {
    BodyCard a;
    BodyCard b;
};

/// Two things met faster than kHitSpeed of the settings.
struct Hit {
    BodyCard a;
    BodyCard b;
    globe::Place at;
    /// From a to b.
    Real3 direction;
    /// Metres per second towards each other.
    float speed = 0.0F;
    /// Newton seconds.
    float strength = 0.0F;
    MaterialId material_a{};
    MaterialId material_b{};
};

struct FellAsleep {
    BodyCard body;
};

struct WokeUp {
    BodyCard body;
};

using Event = std::variant<TouchBegan, TouchEnded, Hit, FellAsleep, WokeUp>;

}  // namespace vw::physics
