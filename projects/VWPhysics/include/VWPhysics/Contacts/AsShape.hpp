#pragma once

#include <VWPhysics/Contacts/BoxPolytope.hpp>
#include <VWPhysics/Contacts/HullPolytope.hpp>
#include <VWPhysics/Contacts/RoundTouch.hpp>
#include <VWPhysics/Shapes/Hull.hpp>
#include <VWPhysics/Shapes/Shape.hpp>

namespace vw::physics {

/// Calls `use` with the shape as it stands at `middle`: as a Round or as a Polytope.
template <typename Use>
[[nodiscard]] bool as_shape(const Shape& shape, Hulls hulls, const Real3& middle, const Turn& turn,
                            Use&& use) {
    if (shape.sort == ShapeSort::Box || shape.sort == ShapeSort::Mesh) {
        return use(BoxPolytope{shape.half, middle, turn});
    }
    if (shape.sort == ShapeSort::Hull) {
        return use(HullPolytope{hulls[shape.hull], shape.radius, middle, turn});
    }
    const auto end = turn.apply({0.0F, shape.half.y, 0.0F});
    return use(Round{{middle - end, middle + end}, shape.radius});
}

}  // namespace vw::physics
