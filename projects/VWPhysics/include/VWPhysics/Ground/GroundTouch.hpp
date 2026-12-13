#pragma once

#include <VWPhysics/Contacts/IPolytope.hpp>
#include <VWPhysics/Contacts/Manifold.hpp>
#include <VWPhysics/Contacts/PointPile.hpp>
#include <VWPhysics/Core/Turn.hpp>
#include <VWPhysics/Ground/GroundPatch.hpp>
#include <VWPhysics/Shapes/Hull.hpp>
#include <VWPhysics/Shapes/Shape.hpp>

#include <array>
#include <cstddef>
#include <cstdint>

namespace vw::physics {

/// Where one thing touches the land. The ground is `a` in the manifolds, and arms are
/// measured from the middle of the thing.
class GroundTouch {
public:
    /// A thing in a valley leans on two slopes, and in a pit on three.
    static constexpr std::size_t kMostManifolds = 3;

    /// `travel` is how far the thing would go in this step.
    GroundTouch(const Shape& shape, Hulls hulls, const Turn& turn, const globe::Place& place,
                const Real3& travel)
        : shape_(shape), hulls_(hulls), turn_(turn), place_(place), travel_(travel) {}

    /// Looks at the cells of a patch that the thing is over. `patch_number` tells the points
    /// of different patches apart.
    void look_at(const GroundPatch& patch, std::uint32_t patch_number);

    /// How many there are, after all patches.
    [[nodiscard]] std::uint32_t write(std::array<Manifold, kMostManifolds>& manifolds) const;

    /// Further apart than this, beyond what they move, two things need not be looked at.
    static constexpr float kMargin = 0.02F;

private:
    struct Triangle {
        Face face;
        std::uint32_t mark = 0;
    };
    struct Pile {
        Real3 normal;
        PointPile points;
    };

    void look_at_cell(const GroundPatch& patch, std::uint32_t column, std::uint32_t row,
                      std::uint32_t mark);
    void stand_on(const Triangle& triangle);
    /// An edge that sticks out, between two triangles with corners `beyond_a` and `beyond_b`.
    void lean_on(const Segment& edge, const Real3& beyond_a, const Real3& beyond_b,
                 std::uint32_t mark);
    [[nodiscard]] PointPile& pile_for(const Real3& normal);
    [[nodiscard]] float margin_towards(const Real3& normal) const;

    const Shape& shape_;
    Hulls hulls_;
    const Turn& turn_;
    globe::Place place_;
    Real3 travel_;
    /// From the middle of the thing to the origin of the patch looked at.
    Real3 to_origin_;
    std::array<Pile, kMostManifolds> piles_{};
    std::uint32_t count_ = 0;
};

}  // namespace vw::physics
