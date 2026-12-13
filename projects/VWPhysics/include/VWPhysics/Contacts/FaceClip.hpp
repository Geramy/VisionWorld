#pragma once

#include <VWPhysics/Contacts/IPolytope.hpp>
#include <VWPhysics/Contacts/PointPile.hpp>

namespace vw::physics {

/// Cuts the side of one shape with the outline of a side of another.
struct FaceClip {
    /// Added to the marks of what is found, so that it stays apart from other findings.
    struct Marks {
        std::uint32_t corners = 0;
        std::uint32_t crossings = 0;
    };

    /// Adds the points of `other` that lie over `face` and not more than `margin` from it.
    /// Each lies half way between the two.
    static void add_points(const Face& face, const Face& other, float margin,
                           const Marks& marks, PointPile& points);

    /// The same for the middle line of a capsule of `radius`.
    static void add_points(const Face& face, const Segment& line, float radius, float margin,
                           const Marks& marks, PointPile& points);
};

}  // namespace vw::physics
