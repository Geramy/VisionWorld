#include <VWClientCore/Things/ShapeMesh.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

using avatar::Vector3;

constexpr float kHalf = 0.5F;

Vector3 cross(const Vector3& a, const Vector3& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

float dot(const Vector3& a, const Vector3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vector3 unit(const Vector3& way) {
    return way * (1.0F / std::sqrt(dot(way, way)));
}

/// On a circle of radius 1 about the upright axis, against the clock as seen from above.
Vector3 on_circle(std::uint32_t number, std::uint32_t around) {
    const auto angle = 2.0F * std::numbers::pi_v<float> * static_cast<float>(number) /
                       static_cast<float>(around);
    return {std::cos(angle), 0.0F, -std::sin(angle)};
}

}  // namespace

ShapeMesh::ShapeMesh(things::Shape shape, std::size_t level) {
    const auto around = std::uint32_t{32} >> level;
    switch (shape) {
        case things::Shape::Box:
            add_box();
            break;
        case things::Shape::Ball:
            add_ball(around);
            break;
        case things::Shape::Cylinder:
            add_cylinder(around);
            break;
        case things::Shape::Cone:
            add_cone(around);
            break;
        case things::Shape::Ramp:
            add_ramp();
            break;
    }
}

std::optional<float> ShapeMesh::meet(const Vector3& from, const Vector3& way) const {
    std::optional<float> nearest;
    for (std::size_t i = 0; i + 2 < corners_.size(); i += 3) {
        const auto& a = points_[corners_[i]].place;
        const auto ab = points_[corners_[i + 1]].place - a;
        const auto ac = points_[corners_[i + 2]].place - a;
        const auto across = cross(way, ac);
        const auto facing = dot(ab, across);
        // Below 0 it would leave the shape, and at 0 pass along it.
        if (facing <= 0.0F) {
            continue;
        }
        const auto to_from = from - a;
        const auto along_ab = dot(to_from, across) / facing;
        const auto other = cross(to_from, ab);
        const auto along_ac = dot(way, other) / facing;
        const auto times = dot(ac, other) / facing;
        if (along_ab >= 0.0F && along_ac >= 0.0F && along_ab + along_ac <= 1.0F && times >= 0.0F) {
            nearest = std::min(nearest.value_or(times), times);
        }
    }
    return nearest;
}

void ShapeMesh::add_box() {
    constexpr auto h = kHalf;
    add_face({{-h, h, h}, {h, h, h}, {h, h, -h}, {-h, h, -h}});
    add_face({{-h, -h, -h}, {h, -h, -h}, {h, -h, h}, {-h, -h, h}});
    add_face({{-h, -h, h}, {h, -h, h}, {h, h, h}, {-h, h, h}});
    add_face({{h, -h, -h}, {-h, -h, -h}, {-h, h, -h}, {h, h, -h}});
    add_face({{h, -h, h}, {h, -h, -h}, {h, h, -h}, {h, h, h}});
    add_face({{-h, -h, -h}, {-h, -h, h}, {-h, h, h}, {-h, h, -h}});
}

void ShapeMesh::add_ramp() {
    constexpr auto h = kHalf;
    add_face({{-h, h, h}, {h, h, h}, {h, -h, -h}, {-h, -h, -h}});
    add_face({{-h, -h, -h}, {h, -h, -h}, {h, -h, h}, {-h, -h, h}});
    add_face({{-h, -h, h}, {h, -h, h}, {h, h, h}, {-h, h, h}});
    add_face({{h, -h, h}, {h, -h, -h}, {h, h, h}});
    add_face({{-h, -h, -h}, {-h, -h, h}, {-h, h, h}});
}

void ShapeMesh::add_ball(std::uint32_t around) {
    const auto rings = around / 2;
    for (std::uint32_t ring = 0; ring <= rings; ++ring) {
        const auto angle =
            std::numbers::pi_v<float> * static_cast<float>(ring) / static_cast<float>(rings);
        for (std::uint32_t i = 0; i <= around; ++i) {
            auto normal = on_circle(i, around) * std::sin(angle);
            normal.y = std::cos(angle);
            static_cast<void>(add_point(normal * kHalf, normal));
        }
    }
    const auto row = around + 1;
    for (std::uint32_t ring = 0; ring < rings; ++ring) {
        for (std::uint32_t i = 0; i < around; ++i) {
            const auto upper = ring * row + i;
            const auto lower = upper + row;
            if (ring > 0) {
                add_triangle(upper, lower, upper + 1);
            }
            if (ring + 1 < rings) {
                add_triangle(upper + 1, lower, lower + 1);
            }
        }
    }
}

void ShapeMesh::add_cylinder(std::uint32_t around) {
    const auto first = static_cast<std::uint32_t>(points_.size());
    for (std::uint32_t i = 0; i <= around; ++i) {
        const auto normal = on_circle(i, around);
        for (const auto height : {kHalf, -kHalf}) {
            auto place = normal * kHalf;
            place.y = height;
            static_cast<void>(add_point(place, normal));
        }
    }
    for (std::uint32_t i = 0; i < around; ++i) {
        const auto upper = first + 2 * i;
        add_triangle(upper, upper + 1, upper + 2);
        add_triangle(upper + 2, upper + 1, upper + 3);
    }
    add_disc(around, kHalf);
    add_disc(around, -kHalf);
}

void ShapeMesh::add_cone(std::uint32_t around) {
    for (std::uint32_t i = 0; i < around; ++i) {
        const auto left = on_circle(i, around);
        const auto right = on_circle(i + 1, around);
        // Its side rises twice as fast as it nears the middle.
        const auto leaning = [](const Vector3& out) { return unit({out.x, kHalf, out.z}); };
        const auto at = [](const Vector3& out) {
            return Vector3{out.x * kHalf, -kHalf, out.z * kHalf};
        };
        const auto tip = add_point({0.0F, kHalf, 0.0F}, leaning(unit(left + right)));
        const auto a = add_point(at(left), leaning(left));
        const auto b = add_point(at(right), leaning(right));
        add_triangle(tip, a, b);
    }
    add_disc(around, -kHalf);
}

void ShapeMesh::add_face(const std::vector<Vector3>& face) {
    const auto normal = unit(cross(face[1] - face[0], face[2] - face[0]));
    const auto first = static_cast<std::uint32_t>(points_.size());
    for (const auto& corner : face) {
        static_cast<void>(add_point(corner, normal));
    }
    for (std::uint32_t i = 2; i < face.size(); ++i) {
        add_triangle(first, first + i - 1, first + i);
    }
}

void ShapeMesh::add_disc(std::uint32_t around, float height) {
    const Vector3 normal{0.0F, height > 0.0F ? 1.0F : -1.0F, 0.0F};
    const auto middle = add_point({0.0F, height, 0.0F}, normal);
    for (std::uint32_t i = 0; i <= around; ++i) {
        auto place = on_circle(i, around) * kHalf;
        place.y = height;
        static_cast<void>(add_point(place, normal));
    }
    for (std::uint32_t i = 1; i <= around; ++i) {
        const auto next = middle + i;
        const bool is_seen_from_above = height > 0.0F;
        add_triangle(middle, is_seen_from_above ? next : next + 1,
                     is_seen_from_above ? next + 1 : next);
    }
}

std::uint16_t ShapeMesh::add_point(const Vector3& place, const Vector3& normal) {
    points_.push_back({.place = place, .normal = normal});
    return static_cast<std::uint16_t>(points_.size() - 1);
}

void ShapeMesh::add_triangle(std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    for (const auto corner : {a, b, c}) {
        corners_.push_back(static_cast<std::uint16_t>(corner));
    }
}

}  // namespace vw::client
