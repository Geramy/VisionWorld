#include <VWPhysics/Contacts/RoundTouch.hpp>

namespace vw::physics {
namespace {

/// Adds where the two lines are `part` along a.
void add(const Round& a, const Round& b, float part_a, float part_b, float margin,
         std::uint32_t mark, PointPile& points, const Real3& normal) {
    const auto on_a = a.line.at(part_a) + normal * a.radius;
    const auto on_b = b.line.at(part_b) - normal * b.radius;
    const auto gap = (on_b - on_a).dot(normal);
    if (gap <= margin) {
        points.add((on_a + on_b) * 0.5F, gap, mark);
    }
}

/// The part of line `b` across from a place on line `a`.
[[nodiscard]] float across_from(const Segment& b, const Real3& place) {
    const auto way = b.to - b.from;
    return between((place - b.from).dot(way) / way.dot(way), 0.0F, 1.0F);
}

}  // namespace

bool RoundTouch::find(const Round& a, const Round& b, float margin, Manifold& manifold) {
    const auto parts = nearest_parts(a.line, b.line);
    const auto way = b.line.at(parts.b) - a.line.at(parts.a);
    const auto squared = way.dot(way);
    const auto furthest = a.radius + b.radius + margin;
    if (squared > furthest * furthest) {
        return false;
    }
    constexpr float kSamePlace = 1.0e-10F;
    const auto metres = std::sqrt(squared);
    if (squared > kSamePlace) {
        manifold.normal = way * (1.0F / metres);
    } else {
        // One in the other: any way out will do, as long as it is always the same.
        const auto along = is_long(a.line) ? a.line.to - a.line.from : b.line.to - b.line.from;
        const Real3 side = along.x * along.x < 0.5F * along.dot(along) ? Real3{1.0F, 0.0F, 0.0F}
                                                                      : Real3{0.0F, 1.0F, 0.0F};
        const auto out = is_long({{}, along}) ? along.cross(side) : side;
        manifold.normal = out.normalized();
    }

    if (is_long(a.line) && is_long(b.line)) {
        const auto way_a = (a.line.to - a.line.from).normalized();
        const auto way_b = (b.line.to - b.line.from).normalized();
        constexpr float kSideBySide = 0.999F;
        if (std::fabs(way_a.dot(way_b)) > kSideBySide) {
            const auto first = across_from(a.line, b.line.from);
            const auto last = across_from(a.line, b.line.to);
            PointPile points;
            add(a, b, first, across_from(b.line, a.line.at(first)), margin, 0, points,
                manifold.normal);
            add(a, b, last, across_from(b.line, a.line.at(last)), margin, 1, points,
                manifold.normal);
            if (!points.is_empty()) {
                points.reduce_into(manifold);
                return true;
            }
        }
    }
    const auto gap = metres - a.radius - b.radius;
    manifold.count = 1;
    manifold.points[0] = {a.line.at(parts.a) + manifold.normal * (a.radius + 0.5F * gap), gap,
                          0.0F, kNearest, 0.0F, 0.0F};
    return true;
}

}  // namespace vw::physics
