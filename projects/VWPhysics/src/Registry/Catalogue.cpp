#include <VWPhysics/Registry/Catalogue.hpp>
#include <VWPhysics/Shapes/HullMaker.hpp>
#include <VWPhysics/Shapes/MeshBvhMaker.hpp>

#include <cmath>
#include <cstdint>

namespace vw::physics {
namespace {

template <typename T, typename Id>
[[nodiscard]] const T* at(const std::vector<std::optional<T>>& shelf, Id id) {
    const auto i = static_cast<std::size_t>(id);
    return i < shelf.size() && shelf[i] ? &*shelf[i] : nullptr;
}

template <typename T, typename Id>
[[nodiscard]] Refusal put(std::vector<std::optional<T>>& shelf, Id id, const T& thing) {
    const auto i = static_cast<std::size_t>(id);
    if (at(shelf, id) != nullptr) {
        return Refusal::NumberTaken;
    }
    if (i >= shelf.size()) {
        shelf.resize(i + 1);
    }
    shelf[i] = thing;
    return Refusal::None;
}

[[nodiscard]] bool is_between(float value, float lowest, float highest) {
    // Also false for what is not a number.
    return value >= lowest && value <= highest;
}

[[nodiscard]] Refusal check_size(const Shape& shape, float largest) {
    const bool is_box = !shape.is_round();
    const Real3 half = is_box ? shape.half : Real3{shape.radius, shape.radius, shape.radius};
    const auto along = is_box ? 0.0F : shape.half.y;
    if (!std::isfinite(half.x + half.y + half.z + along) || along < 0.0F) {
        return Refusal::BadValue;
    }
    if (half.x < Shape::kSmallest || half.y < Shape::kSmallest || half.z < Shape::kSmallest) {
        return Refusal::TooSmall;
    }
    return shape.reach > largest ? Refusal::TooLarge : Refusal::None;
}

}  // namespace

Refusal Catalogue::add(MaterialId id, const Material& material) {
    constexpr float kHeaviest = 25'000.0F;
    if (!is_between(material.friction, 0.0F, 10.0F) || !is_between(material.bounce, 0.0F, 1.0F) ||
        !is_between(material.density, 1.0F, kHeaviest) ||
        !is_between(material.rolling, 0.0F, 1.0F)) {
        return Refusal::BadValue;
    }
    return put(materials_, id, material);
}

Refusal Catalogue::add(ShapeId id, const Shape& shape) {
    const auto refusal =
        (shape.sort == ShapeSort::Hull || shape.sort == ShapeSort::Mesh)
            ? Refusal::BadValue
            : check_size(shape, Shape::kLargestFixed);
    return refusal == Refusal::None ? put(shapes_, id, shape) : refusal;
}

Refusal Catalogue::add(ShapeId id, std::span<const Real3> points) {
    Hull hull;
    if (const auto refusal = HullMaker::make(points, hull); refusal != Refusal::None) {
        return refusal;
    }
    const auto number = static_cast<std::uint32_t>(hulls_.size());
    const Shape shape{hull.half, 1.0F, ShapeSort::Hull, hull.reach, number,
                      hull.cubic_metres};
    if (const auto refusal = check_size(shape, Shape::kLargestFixed); refusal != Refusal::None) {
        return refusal;
    }
    const auto refusal = put(shapes_, id, shape);
    if (refusal == Refusal::None) {
        hulls_.push_back(hull);
    }
    return refusal;
}

Refusal Catalogue::add_mesh(ShapeId id, std::span<const Real3> points,
                            std::span<const std::uint32_t> indices) {
    const auto nodes_before = mesh_nodes_.size();
    const auto tris_before = mesh_triangles_.size();
    MeshHeader header;
    if (const auto refusal =
            MeshBvhMaker::build(points, indices, mesh_nodes_, mesh_triangles_, header);
        refusal != Refusal::None) {
        mesh_nodes_.resize(nodes_before);
        mesh_triangles_.resize(tris_before);
        return refusal;
    }
    const auto number = static_cast<std::uint32_t>(mesh_headers_.size());
    const Shape shape{header.half, 1.0F, ShapeSort::Mesh, header.reach, number,
                      header.cubic_metres};
    if (const auto refusal = check_size(shape, Shape::kLargestFixed); refusal != Refusal::None) {
        mesh_nodes_.resize(nodes_before);
        mesh_triangles_.resize(tris_before);
        return refusal;
    }
    const auto refusal = put(shapes_, id, shape);
    if (refusal == Refusal::None) {
        mesh_headers_.push_back(header);
    } else {
        mesh_nodes_.resize(nodes_before);
        mesh_triangles_.resize(tris_before);
    }
    return refusal;
}

Refusal Catalogue::add(KindId id, const BodyKind& kind) {
    const auto refusal = check(kind);
    return refusal == Refusal::None ? put(kinds_, id, kind) : refusal;
}

const Material* Catalogue::find(MaterialId id) const { return at(materials_, id); }
const Shape* Catalogue::find(ShapeId id) const { return at(shapes_, id); }
const BodyKind* Catalogue::find(KindId id) const { return at(kinds_, id); }

const Hull* Catalogue::find_hull(ShapeId id) const {
    const auto* shape = find(id);
    return shape != nullptr && shape->sort == ShapeSort::Hull ? &hulls_[shape->hull] : nullptr;
}

const MeshHeader* Catalogue::find_mesh(ShapeId id) const {
    const auto* shape = find(id);
    return shape != nullptr && shape->sort == ShapeSort::Mesh ? &mesh_headers_[shape->hull]
                                                              : nullptr;
}

std::vector<Material> Catalogue::all_materials() const {
    std::vector<Material> all(materials_.size());
    for (std::size_t i = 0; i < all.size(); ++i) {
        all[i] = materials_[i].value_or(Material{});
    }
    return all;
}

Refusal Catalogue::check(const BodyKind& kind) const {
    const auto* shape = find(kind.shape);
    if (shape == nullptr || find(kind.material) == nullptr) {
        return Refusal::UnknownNumber;
    }
    constexpr float kHeaviest = 1.0e6F;
    const auto& scale = kind.scale;
    const bool fits = shape->sort == ShapeSort::Box || shape->sort == ShapeSort::Mesh ||
                      (scale.x == scale.z && (scale.x == scale.y || shape->sort == ShapeSort::Capsule));
    if (!is_between(kind.kilograms, 0.0F, kHeaviest) || !fits) {
        return Refusal::BadValue;
    }
    const auto largest = kind.motion == Motion::Fixed ? Shape::kLargestFixed : Shape::kLargest;
    return check_size(shape->scaled(scale), largest);
}

Shape Catalogue::shape_of(const BodyKind& kind) const {
    return find(kind.shape)->scaled(kind.scale);
}

}  // namespace vw::physics
