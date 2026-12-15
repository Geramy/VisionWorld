#pragma once

#include <VWPhysics/Contacts/Manifold.hpp>
#include <VWPhysics/Core/Turn.hpp>
#include <VWPhysics/Shapes/Hull.hpp>
#include <VWPhysics/Shapes/MeshBvh.hpp>
#include <VWPhysics/Shapes/Shape.hpp>

namespace vw::physics {

/// Triangle-mesh BVH narrowphase contact generation against Ball, Capsule, Box, Hull, and Mesh.
struct MeshTouch {
    /// `manifold.offset` leads from the middle of `a` to that of `b`. At least one of `a` or `b`
    /// must have `sort == ShapeSort::Mesh`.
    [[nodiscard]] static bool find(const Shape& a, const Turn& turn_a, const Shape& b,
                                   const Turn& turn_b, Hulls hulls, Meshes meshes, float margin,
                                   Manifold& manifold);
};

}  // namespace vw::physics
