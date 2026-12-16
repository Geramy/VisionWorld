#include "GlbShapes.hpp"

#include "GlbNumbers.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <ranges>
#include <utility>

namespace vw::scan {
namespace {

using avatar::Vector3;

constexpr std::size_t kTriangles = 4;
constexpr std::size_t kStrip = 5;
constexpr std::size_t kFan = 6;

/// For surfaces whose file says nothing about light: each triangle is flat.
Vector3 normal_of(const Vector3& a, const Vector3& b, const Vector3& c) {
    const auto u = b - a;
    const auto v = c - a;
    const Vector3 n{u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x};
    const float length = std::hypot(n.x, n.y, n.z);
    return length > 0.0F && std::isfinite(length) ? n * (1.0F / length) : Vector3{0.0F, 1.0F, 0.0F};
}

/// Gives each corner a point of its own.
template <typename Value>
std::vector<Value> by_corner(const std::vector<Value>& values, const std::vector<std::uint32_t>& corners) {
    std::vector<Value> all;
    all.reserve(corners.size());
    std::ranges::transform(corners, std::back_inserter(all), [&](std::uint32_t at) { return values[at]; });
    return all;
}

}  // namespace

void GlbShapes::add_mesh(std::size_t mesh, std::size_t level, const GlbPlace& place,
                         std::uint8_t part_id) {
    if (corners_.size() <= level) {
        corners_.resize(level + 1);
        model_.levels.resize(level + 1);
    }
    const auto parts = data_.entry("meshes", mesh)["primitives"].AsVector();
    for (std::size_t i = 0; i < parts.size(); ++i) {
        add_part(parts[i].AsMap(), level, place, part_id);
    }
}

void GlbShapes::add_part(const flexbuffers::Map& part, std::size_t number, const GlbPlace& place,
                         std::uint8_t part_id) {
    const auto extensions = part["extensions"].AsMap();
    if (!extensions["KHR_draco_mesh_compression"].IsNull()) {
        throw ModelStop{ModelTrouble::kPacked};
    }
    const auto lists = part["attributes"].AsMap();
    auto points = lists_.floats<3>(GlbNumbers::needed(lists["POSITION"]));
    // Before anything else, so that a small file cannot ask for the same long list for ever.
    count(points.size(), 0);
    auto corners = corners_of(part, points.size());
    if (corners.empty()) {
        return;
    }
    const auto& look = looks_.look_of(GlbNumbers::whole(part["material"]));
    const auto places = GlbNumbers::whole(lists[look.places.list.c_str()]);
    auto picture_places = places ? lists_.floats<2>(*places) : std::vector<std::array<float, 2>>(points.size());
    const auto dyes = GlbNumbers::whole(lists["COLOR_0"]);
    auto colors = dyes ? lists_.colors(*dyes) : std::vector<std::array<float, 3>>{};
    const auto directions = GlbNumbers::whole(lists["NORMAL"]);
    const auto normals = directions ? lists_.floats<3>(*directions) : std::vector<std::array<float, 3>>{};
    if (picture_places.size() != points.size() || (dyes && colors.size() != points.size()) ||
        (directions && normals.size() != points.size()) ||
        std::ranges::any_of(corners, [&](std::uint32_t at) { return at >= points.size(); })) {
        throw ModelStop{ModelTrouble::kDamaged};
    }
    if (!directions) {
        points = by_corner(points, corners);
        picture_places = by_corner(picture_places, corners);
        colors = dyes ? by_corner(colors, corners) : colors;
        std::iota(corners.begin(), corners.end(), 0U);
    }
    count(directions ? 0 : points.size(), corners.size());

    auto& level = model_.levels[number];
    const auto first = level.points.size();
    std::ranges::transform(points, std::back_inserter(level.points),
                           [&](const auto& point) { return place.point(point); });
    std::ranges::transform(normals, std::back_inserter(level.normals),
                           [&](const auto& normal) { return place.direction(normal); });
    std::ranges::transform(picture_places, std::back_inserter(level.picture_places),
                           [&](const auto& point) { return look.places.of(point); });
    if (dyes || !level.colors.empty()) {
        level.colors.resize(first, {1.0F, 1.0F, 1.0F});
        level.colors.insert(level.colors.end(), colors.begin(), colors.end());
        level.colors.resize(level.points.size(), {1.0F, 1.0F, 1.0F});
    }
    if (part_id != 0 || !level.vertex_parts.empty()) {
        level.vertex_parts.resize(first, 0);
        level.vertex_parts.resize(level.points.size(), part_id);
    }
    auto& all = corners_[number][look.material];
    for (std::size_t i = 0; i < corners.size(); i += 3) {
        std::array<std::uint32_t, 3> triangle{corners[i], corners[i + 1], corners[i + 2]};
        if (place.is_mirror()) {
            std::swap(triangle[1], triangle[2]);
        }
        for (auto& corner : triangle) {
            corner += static_cast<std::uint32_t>(first);
            all.push_back(corner);
        }
        if (!directions) {
            const auto& made = level.points;
            level.normals.insert(level.normals.end(), 3,
                                 normal_of(made[triangle[0]], made[triangle[1]], made[triangle[2]]));
        }
    }
}

GlbShapes::Corners GlbShapes::corners_of(const flexbuffers::Map& part, std::size_t points) const {
    const auto mode = GlbNumbers::whole(part["mode"]).value_or(kTriangles);
    if (mode < kTriangles) {
        return {};
    }
    Corners listed;
    if (const auto list = GlbNumbers::whole(part["indices"])) {
        listed = lists_.corners(*list);
    } else {
        listed.resize(points);
        std::iota(listed.begin(), listed.end(), 0U);
    }
    if (mode == kTriangles) {
        return listed.size() % 3 == 0 ? listed : throw ModelStop{ModelTrouble::kDamaged};
    }
    if (mode != kStrip && mode != kFan) {
        throw ModelStop{ModelTrouble::kDamaged};
    }
    Corners corners;
    for (std::size_t i = 2; i < listed.size(); ++i) {
        const bool is_turned = mode == kStrip && i % 2 == 1;
        const auto before = mode == kFan ? listed[0] : listed[i - 2];
        corners.insert(corners.end(), {is_turned ? listed[i - 1] : before,
                                       is_turned ? before : listed[i - 1], listed[i]});
    }
    return corners;
}

void GlbShapes::count(std::size_t points, std::size_t corners) {
    points_ += points;
    corner_count_ += corners;
    const auto most = data_.limits().triangles * 3;
    if (points_ > most || corner_count_ > most) {
        throw ModelStop{ModelTrouble::kTooManyTriangles};
    }
}

void GlbShapes::finish() {
    for (std::size_t i = 0; i < corners_.size(); ++i) {
        auto& level = model_.levels[i];
        for (const auto& [material, corners] : corners_[i]) {
            level.parts.push_back({level.corners.size(), corners.size(), material});
            level.corners.insert(level.corners.end(), corners.begin(), corners.end());
        }
    }
}

}  // namespace vw::scan
