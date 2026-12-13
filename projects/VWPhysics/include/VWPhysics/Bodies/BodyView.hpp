#pragma once

#include <VWPhysics/Core/Real3.hpp>
#include <VWPhysics/Core/Turn.hpp>
#include <VWPhysics/Registry/BodyCard.hpp>
#include <VWPhysics/Shapes/Shape.hpp>
#include <VWShared/Globe/Place.hpp>

namespace vw::physics {

/// How a thing is right now.
struct BodyView {
    BodyCard card;
    /// The middle of its mass.
    globe::Place place;
    Turn turn;
    /// Metres per second, in the axes of the planet.
    Real3 speed;
    /// Radians per second about an axis of that length.
    Real3 spin;
    float kilograms = 0.0F;
    bool is_asleep = false;
    Shape shape;
};

}  // namespace vw::physics
