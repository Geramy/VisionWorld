#pragma once

#include <VWPhysics/Registry/BodyKind.hpp>
#include <VWPhysics/Registry/Material.hpp>
#include <VWPhysics/Registry/Refusal.hpp>
#include <VWPhysics/Shapes/Hull.hpp>
#include <VWPhysics/Shapes/MeshBvh.hpp>
#include <VWPhysics/Shapes/Shape.hpp>

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace vw::physics {

/// Everything that is described by numbers instead of code. Filled once, before the world is
/// made from it. add() says why it refuses something; the world then goes without it.
class Catalogue {
public:
    [[nodiscard]] Refusal add(MaterialId id, const Material& material);
    [[nodiscard]] Refusal add(ShapeId id, const Shape& shape);
    /// The hull around some points, see HullMaker. find_hull() then says where its middle is.
    [[nodiscard]] Refusal add(ShapeId id, std::span<const Real3> points);
    /// Triangle mesh BVH for concave/hollow shapes (e.g., helicopter cabins, doorways, imported GLBs).
    [[nodiscard]] Refusal add_mesh(ShapeId id, std::span<const Real3> points,
                                   std::span<const std::uint32_t> indices);
    /// Its shape and material have to be there already.
    [[nodiscard]] Refusal add(KindId id, const BodyKind& kind);

    [[nodiscard]] const Material* find(MaterialId id) const;
    [[nodiscard]] const Shape* find(ShapeId id) const;
    [[nodiscard]] const BodyKind* find(KindId id) const;
    /// Nothing for shapes that are no hull.
    [[nodiscard]] const Hull* find_hull(ShapeId id) const;
    [[nodiscard]] const MeshHeader* find_mesh(ShapeId id) const;
    [[nodiscard]] Hulls hulls() const { return hulls_; }
    [[nodiscard]] Meshes meshes() const { return {mesh_headers_, mesh_nodes_, mesh_triangles_}; }

    /// By their numbers. Numbers that nobody gave have the usual one.
    [[nodiscard]] std::vector<Material> all_materials() const;

    /// Whether something can be made so, with numbers that are all registered.
    [[nodiscard]] Refusal check(const BodyKind& kind) const;
    /// The shape of something that passed check(), in its size.
    [[nodiscard]] Shape shape_of(const BodyKind& kind) const;

private:
    template <typename T>
    using Shelf = std::vector<std::optional<T>>;

    Shelf<Material> materials_;
    Shelf<Shape> shapes_;
    std::vector<Hull> hulls_;
    std::vector<MeshHeader> mesh_headers_;
    std::vector<MeshNode> mesh_nodes_;
    std::vector<MeshTriangle> mesh_triangles_;
    Shelf<BodyKind> kinds_;
};

}  // namespace vw::physics
