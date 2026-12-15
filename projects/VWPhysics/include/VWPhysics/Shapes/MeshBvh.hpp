#pragma once

#include <VWPhysics/Core/Real3.hpp>
#include <cstddef>
#include <cstdint>
#include <span>

namespace vw::physics {

/// 32-byte linear BVH node (2 per 64-byte cache line on CPU, Apple10, and AMD RDNA3.5/4).
/// If `count > 0`, leaf covering triangles `[first_or_left, first_or_left + count)`.
/// If `count == 0`, internal node whose children sit side by side at `first_or_left` and
/// `first_or_left + 1`.
struct alignas(16) MeshNode {
    float min_x = 0.0F;
    float min_y = 0.0F;
    float min_z = 0.0F;
    std::uint32_t first_or_left = 0;
    float max_x = 0.0F;
    float max_y = 0.0F;
    float max_z = 0.0F;
    std::uint32_t count = 0;
};
static_assert(sizeof(MeshNode) == 32);

/// 64-byte precomputed triangle in mesh-local space (1 exact cache line, 4x float4 loads).
struct alignas(16) MeshTriangle {
    Real3 a{};
    float pad0 = 0.0F;
    Real3 e1{};
    float pad1 = 0.0F;
    Real3 e2{};
    float pad2 = 0.0F;
    Real3 normal{};
    std::uint32_t part_id = 0;
};
static_assert(sizeof(MeshTriangle) == 64);

/// 64-byte descriptor for one triangle mesh stored inside the flat `Meshes` buffers.
struct alignas(16) MeshHeader {
    std::uint32_t node_offset = 0;
    std::uint32_t node_count = 0;
    std::uint32_t tri_offset = 0;
    std::uint32_t tri_count = 0;
    Real3 half{};
    float reach = 0.0F;
    Real3 middle{};
    float cubic_metres = 0.0F;
    std::uint32_t vertex_count = 0;
    std::uint32_t pad[3]{};
};
static_assert(sizeof(MeshHeader) == 64);

/// Non-owning flat view of all triangle meshes in a world, readable identically by CPU and GPU.
struct Meshes {
    std::span<const MeshHeader> headers{};
    std::span<const MeshNode> nodes{};
    std::span<const MeshTriangle> triangles{};

    [[nodiscard]] bool empty() const { return headers.empty(); }
};

}  // namespace vw::physics
