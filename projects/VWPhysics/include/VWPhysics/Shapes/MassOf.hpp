#pragma once

#include <VWPhysics/Core/Real3.hpp>
#include <VWPhysics/Shapes/Hull.hpp>
#include <VWPhysics/Shapes/Shape.hpp>

namespace vw::physics {

/// How heavy something is and how hard to turn.
struct MassOf {
    float kilograms = 0.0F;
    /// About its own axes: kilograms times square metres.
    Real3 inertia;

    /// Filled evenly. With `kilograms` 0 the density decides.
    [[nodiscard]] static MassOf shape(const Shape& shape, Hulls hulls, float density,
                                      float kilograms);
};

}  // namespace vw::physics
