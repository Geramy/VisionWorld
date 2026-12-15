#pragma once

#include <VWPhysics/Backends/Loom/ChipArray.hpp>
#include <VWPhysics/Backends/Loom/IChip.hpp>
#include <VWPhysics/Contacts/Manifold.hpp>
#include <VWPhysics/Core/Real3.hpp>
#include <VWPhysics/Core/Turn.hpp>
#include <VWPhysics/Queries/ShapeRay.hpp>
#include <VWPhysics/Shapes/Hull.hpp>
#include <VWPhysics/Shapes/MeshBvh.hpp>
#include <VWPhysics/Shapes/Shape.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>

namespace vw::physics {

/// 128-byte flat input for one GPU mesh-vs-primitive narrowphase pair (exact 2 cache lines).
struct alignas(16) MeshPairWork {
    Shape mesh_shape{};
    Turn mesh_turn{};
    Shape other_shape{};
    Turn other_turn{};
    Real3 offset{};
    float margin = 0.02F;
    std::uint32_t flipped = 0;  // 0: a=mesh, b=other; 1: a=other, b=mesh
    std::uint32_t pad[3]{};
};
static_assert(sizeof(MeshPairWork) == 128);

/// 64-byte flat input for one GPU mesh raycast (1 exact cache line).
struct alignas(16) MeshRayWork {
    Shape mesh_shape{};
    Turn mesh_turn{};
    Real3 from{};
    float pad0 = 0.0F;
    Real3 way{};
    float pad1 = 0.0F;
};
static_assert(sizeof(MeshRayWork) == 80);

/// 32-byte flat output for one GPU mesh raycast.
struct alignas(16) MeshRayOut {
    float part = 0.0F;
    Real3 normal{};
    std::uint32_t hit = 0;
    std::uint32_t pad[3]{};
};
static_assert(sizeof(MeshRayOut) == 32);

/// Uniform dispatch header passed to GPU mesh kernels.
struct alignas(16) MeshDispatchInfo {
    std::uint32_t count = 0;
    std::uint32_t header_count = 0;
    std::uint32_t hull_count = 0;
    std::uint32_t pad = 0;
};
static_assert(sizeof(MeshDispatchInfo) == 16);

/// Runs BVH triangle-mesh contacts and raycasts on a GPU chip (Apple Metal, AMD gfx1151/gfx1201).
/// Keeps mesh BVH buffers resident on the GPU and re-uploads only when mesh counts change.
class ChipMeshContacts {
public:
    template <typename Chip>
    [[nodiscard]] bool load(Chip& chip) {
        contacts_kernel_ = chip.load("MeshContacts");
        rays_kernel_ = chip.load("MeshRays");
        return contacts_kernel_ != KernelId::None && rays_kernel_ != KernelId::None;
    }

    /// Uploads mesh BVH + hull buffers to GPU if changed (0 bytes copied on steady-state frames).
    template <typename Chip>
    [[nodiscard]] bool sync_geometry(Chip& chip, Meshes meshes, Hulls hulls) {
        if (meshes.headers.size() != uploaded_headers_ || meshes.nodes.size() != uploaded_nodes_ ||
            meshes.triangles.size() != uploaded_tris_) {
            if (!(meshes.headers.empty() ? headers_.make_room(chip, 1)
                                         : headers_.copy(chip, meshes.headers)) ||
                !(meshes.nodes.empty() ? nodes_.make_room(chip, 1)
                                       : nodes_.copy(chip, meshes.nodes)) ||
                !(meshes.triangles.empty() ? triangles_.make_room(chip, 1)
                                           : triangles_.copy(chip, meshes.triangles))) {
                return false;
            }
            uploaded_headers_ = meshes.headers.size();
            uploaded_nodes_ = meshes.nodes.size();
            uploaded_tris_ = meshes.triangles.size();
        }
        if (hulls.size() != uploaded_hulls_ || uploaded_hulls_ == 0) {
            if (!(hulls.empty() ? hulls_.make_room(chip, 1) : hulls_.copy(chip, hulls))) {
                return false;
            }
            uploaded_hulls_ = hulls.size();
        }
        return true;
    }

    /// Runs a batch of mesh-vs-primitive narrowphase contact tests on the GPU.
    template <typename Chip>
    [[nodiscard]] bool run_contacts(Chip& chip, Meshes meshes, Hulls hulls,
                                    std::span<const MeshPairWork> work, std::span<Manifold> out) {
        if (work.empty()) {
            return true;
        }
        if (out.size() < work.size() || !sync_geometry(chip, meshes, hulls) ||
            !pair_work_.copy(chip, work) || !pair_out_.make_room(chip, work.size()) ||
            !info_.make_room(chip, 1)) {
            return false;
        }
        info_[0] = {static_cast<std::uint32_t>(work.size()),
                    static_cast<std::uint32_t>(meshes.headers.size()),
                    static_cast<std::uint32_t>(hulls.size()), 0};
        const std::array args{info_.memory(),      headers_.memory(),  nodes_.memory(),
                              triangles_.memory(), hulls_.memory(),    pair_work_.memory(),
                              pair_out_.memory()};
        chip.launch(contacts_kernel_, args, work.size(), Order::AfterAll);
        chip.send();
        if (!chip.finish()) {
            return false;
        }
        std::memcpy(out.data(), pair_out_.memory().data, work.size() * sizeof(Manifold));
        return true;
    }

    /// Runs a batch of BVH raycasts against triangle meshes on the GPU.
    template <typename Chip>
    [[nodiscard]] bool run_rays(Chip& chip, Meshes meshes, std::span<const MeshRayWork> work,
                                std::span<MeshRayOut> out) {
        if (work.empty()) {
            return true;
        }
        if (out.size() < work.size() || !sync_geometry(chip, meshes, {}) ||
            !ray_work_.copy(chip, work) || !ray_out_.make_room(chip, work.size()) ||
            !info_.make_room(chip, 1)) {
            return false;
        }
        info_[0] = {static_cast<std::uint32_t>(work.size()),
                    static_cast<std::uint32_t>(meshes.headers.size()), 0, 0};
        const std::array args{info_.memory(), headers_.memory(), nodes_.memory(),
                              triangles_.memory(), ray_work_.memory(), ray_out_.memory()};
        chip.launch(rays_kernel_, args, work.size(), Order::AfterAll);
        chip.send();
        if (!chip.finish()) {
            return false;
        }
        std::memcpy(out.data(), ray_out_.memory().data, work.size() * sizeof(MeshRayOut));
        return true;
    }

private:
    static constexpr auto kIn = MemoryUse::FromProcessor;
    static constexpr auto kOut = MemoryUse::ToProcessor;

    KernelId contacts_kernel_ = KernelId::None;
    KernelId rays_kernel_ = KernelId::None;
    std::size_t uploaded_headers_ = 0;
    std::size_t uploaded_nodes_ = 0;
    std::size_t uploaded_tris_ = 0;
    std::size_t uploaded_hulls_ = 0;
    ChipArray<MeshDispatchInfo, kIn> info_;
    ChipArray<MeshHeader, kIn> headers_;
    ChipArray<MeshNode, kIn> nodes_;
    ChipArray<MeshTriangle, kIn> triangles_;
    ChipArray<Hull, kIn> hulls_;
    ChipArray<MeshPairWork, kIn> pair_work_;
    ChipArray<Manifold, kOut> pair_out_;
    ChipArray<MeshRayWork, kIn> ray_work_;
    ChipArray<MeshRayOut, kOut> ray_out_;
};

}  // namespace vw::physics
