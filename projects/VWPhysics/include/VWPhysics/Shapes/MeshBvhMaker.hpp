#pragma once

#include <VWPhysics/Core/Real3.hpp>
#include <VWPhysics/Registry/Refusal.hpp>
#include <VWPhysics/Shapes/MeshBvh.hpp>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace vw::physics {

/// Builds a compact Surface Area Heuristic (SAH) binary BVH from indexed mesh vertices.
class MeshBvhMaker {
public:
    static constexpr std::uint32_t kLeafTriangles = 4;
    static constexpr std::size_t kMaxTriangles = 65'536;
    static constexpr std::uint32_t kMaxDepth = 30;

    /// Appends the built mesh onto `nodes` and `triangles`, writing its `MeshHeader`.
    /// Optional `tri_parts` (one 1-based part ID per triangle) tags each `MeshTriangle::part_id`.
    [[nodiscard]] static Refusal build(std::span<const Real3> points,
                                       std::span<const std::uint32_t> indices,
                                       std::vector<MeshNode>& nodes,
                                       std::vector<MeshTriangle>& triangles,
                                       MeshHeader& header,
                                       std::span<const std::uint32_t> tri_parts = {});
};

}  // namespace vw::physics
