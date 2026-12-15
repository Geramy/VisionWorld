#pragma once

#include <VWPhysics/Core/Real3.hpp>
#include <VWPhysics/Core/Turn.hpp>
#include <VWPhysics/Shapes/Hull.hpp>
#include <VWPhysics/Shapes/MeshBvh.hpp>
#include <VWPhysics/Shapes/Shape.hpp>

#include <optional>

namespace vw::physics {

/// A straight way from one point to another.
struct Ray {
    Real3 from;
    Real3 way;
};

struct RayHit {
    /// Of the way, from 0 to 1.
    float part = 0.0F;
    /// Out of the surface, length 1.
    Real3 normal;
};

/// Where a ray enters a shape.
struct ShapeRay {
    /// `ray` is measured from the middle of the shape. Nothing when it misses, and also when
    /// it begins inside: whoever is in something should be able to leave it.
    [[nodiscard]] static std::optional<RayHit> cast(const Shape& shape, Hulls hulls,
                                                    const Turn& turn, const Ray& ray,
                                                    Meshes meshes = {});
};

}  // namespace vw::physics
