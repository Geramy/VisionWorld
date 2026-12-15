#pragma once

#include <VWPhysics/Contacts/Manifold.hpp>
#include <VWPhysics/Core/Turn.hpp>
#include <VWPhysics/Shapes/Hull.hpp>
#include <VWPhysics/Shapes/MeshBvh.hpp>
#include <VWPhysics/Shapes/Shape.hpp>

namespace vw::physics {

/// Whether and where two things touch.
struct ShapeTouch {
    /// `manifold.offset` leads from the middle of `a` to that of `b`. Fills in the normal and
    /// the points, also those that are up to `margin` apart still. False when there are none.
    [[nodiscard]] static bool find(const Shape& a, const Turn& turn_a, const Shape& b,
                                   const Turn& turn_b, Hulls hulls, float margin,
                                   Manifold& manifold, Meshes meshes = {});
};

}  // namespace vw::physics
