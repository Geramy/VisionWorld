#pragma once

#include <VWShared/Avatar/Vector3.hpp>
#include <VWShared/Things/Shape.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace vw::client {

/// The surface of a shape that fills the box from -0.5 to 0.5 on each side. Its triangles run
/// against the clock when they are seen from outside.
class ShapeMesh {
public:
    struct Point {
        avatar::Vector3 place;
        /// Out of the surface, 1 long.
        avatar::Vector3 normal;
    };

    /// 0 is the finest, as counted in ShapeFacts. Each next one has about a quarter of the
    /// triangles of the one before, where the shape is round.
    static constexpr std::size_t kLevels = 3;

    ShapeMesh(things::Shape shape, std::size_t level);

    [[nodiscard]] const std::vector<Point>& points() const { return points_; }
    /// Three for each triangle.
    [[nodiscard]] const std::vector<std::uint16_t>& corners() const { return corners_; }

    /// How often `way` fits between `from` and where it enters the surface. Empty when it does
    /// not meet it.
    [[nodiscard]] std::optional<float> meet(const avatar::Vector3& from,
                                            const avatar::Vector3& way) const;

private:
    using Vector3 = avatar::Vector3;

    void add_box();
    void add_ramp();
    void add_ball(std::uint32_t around);
    void add_cylinder(std::uint32_t around);
    void add_cone(std::uint32_t around);

    /// A flat face with its corners against the clock.
    void add_face(const std::vector<Vector3>& face);
    /// A round face at that height, seen from above or below.
    void add_disc(std::uint32_t around, float height);
    [[nodiscard]] std::uint16_t add_point(const Vector3& place, const Vector3& normal);
    void add_triangle(std::uint32_t a, std::uint32_t b, std::uint32_t c);

    std::vector<Point> points_;
    std::vector<std::uint16_t> corners_;
};

}  // namespace vw::client
