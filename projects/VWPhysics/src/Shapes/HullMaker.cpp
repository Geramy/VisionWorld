#include <VWPhysics/Shapes/HullMaker.hpp>
#include <VWPhysics/Shapes/HullMass.hpp>

#include <algorithm>
#include <bit>
#include <cmath>

namespace vw::physics {
namespace {

using globe::Vector;

[[nodiscard]] constexpr std::uint64_t bit(std::size_t i) { return std::uint64_t{1} << i; }

}  // namespace

Refusal HullMaker::make(std::span<const Real3> points, Hull& hull) {
    HullMaker maker;
    if (const auto refusal = maker.take_points(points); refusal != Refusal::None) {
        return refusal;
    }
    maker.find_planes();
    Hull made;
    if (const auto refusal = maker.write_sides(made); refusal != Refusal::None) {
        return refusal;
    }
    if (const auto refusal = maker.write_edges(made); refusal != Refusal::None) {
        return refusal;
    }
    HullMass::settle(made);
    hull = made;
    return Refusal::None;
}

Refusal HullMaker::take_points(std::span<const Real3> points) {
    if (points.size() > kMostPoints) {
        return Refusal::TooMany;
    }
    double size = 0.0;
    for (const auto& point : points) {
        const auto way = (point - points.front()).wide();
        if (!std::isfinite(way.dot(way))) {
            return Refusal::BadValue;
        }
        size = std::max(size, way.length());
    }
    constexpr double kSamePart = 0.0005;
    same_ = kSamePart * size;
    for (const auto& point : points) {
        const auto place = point.wide();
        const bool is_known = std::ranges::any_of(points_, [&](const Vector& known) {
            return (known - place).length() <= same_;
        });
        if (!is_known) {
            points_.push_back(place);
        }
    }
    return points_.size() < 4 ? Refusal::BadValue : Refusal::None;
}

void HullMaker::find_planes() {
    for (std::size_t i = 0; i < points_.size(); ++i) {
        for (std::size_t j = i + 1; j < points_.size(); ++j) {
            const auto first = points_[j] - points_[i];
            for (std::size_t k = j + 1; k < points_.size(); ++k) {
                const auto across = first.cross(points_[k] - points_[i]);
                // The three are hardly more than a line.
                if (across.length() <= same_ * first.length()) {
                    continue;
                }
                const auto normal = across.normalized();
                try_plane(points_[i], normal);
                try_plane(points_[i], normal * -1.0);
            }
        }
    }
    for (auto& plane : planes_) {
        outline(plane);
    }
}

void HullMaker::try_plane(const Vector& from, const Vector& normal) {
    std::uint64_t in_plane = 0;
    for (std::size_t i = 0; i < points_.size(); ++i) {
        const auto height = normal.dot(points_[i] - from);
        if (height > same_) {
            return;
        }
        in_plane |= height >= -same_ ? bit(i) : 0;
    }
    keep(normal, in_plane);
}

void HullMaker::keep(const Vector& normal, std::uint64_t points) {
    for (auto& plane : planes_) {
        constexpr double kAlike = 0.99;
        if (plane.normal.dot(normal) < kAlike) {
            continue;
        }
        const auto both = plane.points & points;
        if (both == points) {
            return;
        }
        if (both == plane.points) {
            plane = {normal, points, {}};
            return;
        }
    }
    planes_.push_back({normal, points, {}});
}

/// Goes around the outside, always on to the point that has no other to its right. After
/// Jarvis, On the identification of the convex hull of a finite set of points (1973).
void HullMaker::outline(Plane& plane) const {
    const auto is_in = [&](std::uint32_t i) { return (plane.points & bit(i)) != 0; };
    std::uint32_t start = 0;
    const auto side = points_[static_cast<std::size_t>(std::countr_zero(plane.points))];
    double furthest = -1.0;
    for (std::uint32_t i = 0; i < points_.size(); ++i) {
        const auto away = (points_[i] - side).length();
        if (is_in(i) && away > furthest) {
            furthest = away;
            start = i;
        }
    }
    auto now = start;
    do {
        plane.corners.push_back(now);
        auto next = now;
        for (std::uint32_t i = 0; i < points_.size(); ++i) {
            if (!is_in(i) || i == now) {
                continue;
            }
            const auto best = points_[next] - points_[now];
            const auto way = points_[i] - points_[now];
            const auto left = plane.normal.dot(best.cross(way));
            const auto same = same_ * best.length();
            if (next == now || left < -same || (left <= same && way.length() > best.length())) {
                next = i;
            }
        }
        now = next;
    } while (now != start && plane.corners.size() <= points_.size());
}

Refusal HullMaker::write_sides(Hull& hull) {
    if (planes_.size() < 4) {
        return Refusal::BadValue;
    }
    if (planes_.size() > Hull::kMostFaces) {
        return Refusal::TooMany;
    }
    std::vector<std::uint32_t> number(points_.size(), Hull::kMostCorners);
    for (const auto& plane : planes_) {
        if (plane.corners.size() > Hull::kMostFaceCorners) {
            return Refusal::TooMany;
        }
        auto& side = hull.sides[hull.side_count++];
        side.normal = Real3::from(plane.normal);
        for (const auto point : plane.corners) {
            if (number[point] == Hull::kMostCorners) {
                if (hull.corner_count == Hull::kMostCorners) {
                    return Refusal::TooMany;
                }
                number[point] = hull.corner_count;
                hull.corners[hull.corner_count++] = Real3::from(points_[point]);
            }
            side.corners[side.count++] = static_cast<std::uint8_t>(number[point]);
        }
    }
    return Refusal::None;
}

Refusal HullMaker::write_edges(Hull& hull) const {
    for (std::uint32_t i = 0; i < hull.side_count; ++i) {
        const auto& side = hull.sides[i];
        for (std::uint32_t k = 0; k < side.count; ++k) {
            const auto from = side.corners[k];
            const auto to = side.corners[(k + 1) % side.count];
            // The side across has the same edge the other way around.
            if (from > to) {
                continue;
            }
            if (hull.edge_count == Hull::kMostEdges) {
                return Refusal::BadValue;
            }
            const auto way = (hull.corners[to] - hull.corners[from]).normalized();
            std::uint32_t direction = 0;
            constexpr float kParallel = 1.0e-5F;
            while (direction < hull.direction_count) {
                const auto across = way.cross(hull.directions[direction]);
                if (across.dot(across) < kParallel) {
                    break;
                }
                ++direction;
            }
            if (direction == hull.direction_count) {
                hull.directions[hull.direction_count++] = way;
            }
            hull.edges[hull.edge_count++] = {from, to, static_cast<std::uint8_t>(direction)};
        }
    }
    // Euler: anything else has a hole.
    return hull.corner_count + hull.side_count == hull.edge_count + 2 ? Refusal::None
                                                                      : Refusal::BadValue;
}

}  // namespace vw::physics
