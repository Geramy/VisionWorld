#pragma once

#include <VWPhysics/Registry/Refusal.hpp>
#include <VWPhysics/Shapes/Hull.hpp>

#include <cstdint>
#include <span>
#include <vector>

namespace vw::physics {

/// Makes a Hull out of points. Tries every plane through three of them, which is slow for
/// many points but has no special cases, and shapes are made once.
class HullMaker {
public:
    static constexpr std::size_t kMostPoints = 64;

    /// Points inside do not matter. Writes `hull` only when it returns Refusal::None.
    [[nodiscard]] static Refusal make(std::span<const Real3> points, Hull& hull);

private:
    struct Plane {
        globe::Vector normal;
        /// One bit for each point that lies in it.
        std::uint64_t points = 0;
        /// The outline, seen from outside against the clock.
        std::vector<std::uint32_t> corners;
    };

    [[nodiscard]] Refusal take_points(std::span<const Real3> points);
    void find_planes();
    void try_plane(const globe::Vector& from, const globe::Vector& normal);
    void keep(const globe::Vector& normal, std::uint64_t points);
    void outline(Plane& plane) const;
    [[nodiscard]] Refusal write_sides(Hull& hull);
    [[nodiscard]] Refusal write_edges(Hull& hull) const;

    std::vector<globe::Vector> points_;
    std::vector<Plane> planes_;
    /// Nearer than this is the same place, or in the same plane.
    double same_ = 0.0;
};

}  // namespace vw::physics
