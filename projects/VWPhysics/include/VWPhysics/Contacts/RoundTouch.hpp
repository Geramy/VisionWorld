#pragma once

#include <VWPhysics/Contacts/FaceClip.hpp>
#include <VWPhysics/Contacts/Nearest.hpp>
#include <VWPhysics/Contacts/PointPile.hpp>

namespace vw::physics {

/// A ball or a capsule: everything within `radius` of a line.
struct Round {
    Segment line;
    float radius = 0.0F;
};

/// What round things touch. Normals lead from the first to the second.
struct RoundTouch {
    [[nodiscard]] static bool find(const Round& a, const Round& b, float margin,
                                   Manifold& manifold);

    template <Polytope Shape>
    [[nodiscard]] static bool find(const Shape& shape, const Round& round, float margin,
                                   Manifold& manifold) {
        const auto near = Nearest::between_line_and(shape, round.line);
        if (near.is_inside) {
            return push_out(shape, round, margin, manifold);
        }
        const auto gap = near.metres - round.radius;
        if (gap > margin) {
            return false;
        }
        manifold.normal = (near.on_line - near.on_shape) * (1.0F / near.metres);
        if (is_long(round.line)) {
            // A capsule that lies flat needs two points.
            constexpr float kFlat = 0.999F;
            const auto face = shape.face_towards(manifold.normal);
            if (face.normal.dot(manifold.normal) > kFlat && lie_on(face, round, margin, manifold)) {
                return true;
            }
        }
        manifold.count = 1;
        manifold.points[0] = {(near.on_shape + near.on_line - manifold.normal * round.radius) *
                                  0.5F,
                              gap, 0.0F, kNearest, 0.0F, 0.0F};
        return true;
    }

private:
    static constexpr std::uint32_t kNearest = 2;

    [[nodiscard]] static bool is_long(const Segment& line) {
        constexpr float kPoint = 1.0e-10F;
        const auto way = line.to - line.from;
        return way.dot(way) > kPoint;
    }

    [[nodiscard]] static bool lie_on(const Face& face, const Round& round, float margin,
                                     Manifold& manifold) {
        PointPile points;
        FaceClip::add_points(face, round.line, round.radius, margin, {}, points);
        if (points.is_empty()) {
            return false;
        }
        manifold.normal = face.normal;
        points.reduce_into(manifold);
        return true;
    }

    /// The line itself is in the shape: out through the nearest side.
    template <Polytope Shape>
    [[nodiscard]] static bool push_out(const Shape& shape, const Round& round, float margin,
                                       Manifold& manifold) {
        const auto way = round.line.at(0.5F) - shape.middle();
        float best = -3.0e38F;
        for (std::size_t i = 0; i < shape.axis_count(); ++i) {
            auto normal = shape.axis(i);
            if (Shape::kIsEven && way.dot(normal) < 0.0F) {
                normal = -normal;
            }
            const auto from = normal.dot(round.line.from);
            const auto to = normal.dot(round.line.to);
            const auto gap =
                (from < to ? from : to) - normal.dot(shape.middle()) - shape.reach(normal);
            if (gap > best) {
                best = gap;
                manifold.normal = normal;
            }
        }
        if (!lie_on(shape.face_towards(manifold.normal), round, margin, manifold)) {
            manifold.count = 1;
            manifold.points[0] = {round.line.at(0.5F), best - round.radius, 0.0F, kNearest, 0.0F, 0.0F};
        }
        return true;
    }
};

}  // namespace vw::physics
