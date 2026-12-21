#pragma once

#include <VWLoomRender/Scene/LoomAmdBvh4.hpp>
#include <VWLoomRender/Scene/LoomBvhBuilder.hpp>
#include <VWLoomRender/Scene/LoomSceneTypes.hpp>
#include <VWPhysics/Backends/Loom/IChip.hpp>
#include <VWPhysics/Backends/Loom/MetalRtAccel.hpp>
#include <VWPhysics/Stages/IBackEnd.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <span>
#include <unordered_map>
#include <vector>

namespace vw::loom_render {

/// Detects at compile time whether `Chip` provides native Apple Metal acceleration structures.
template <typename Chip>
concept HasMetalRtAccel = requires(Chip& c, std::span<const physics::MeshTriangle> t,
                                   std::span<const physics::RtBlasSlice> s,
                                   std::span<const physics::RtInstanceDesc> i) {
    { c.has_hardware_rt() } -> std::same_as<bool>;
    { c.sync_rt_blas(t, s) } -> std::same_as<bool>;
    { c.sync_rt_tlas(i) } -> std::same_as<physics::ChipMemory>;
};

/// Detects at compile time whether `Chip` is an AMD RDNA 3.5 / 4 GPU (`LoomGfx1151` / `LoomGfx1201`).
template <typename Chip>
concept HasAmdHwBvh = (Chip::kId == physics::BackEndId::LoomGfx1151 ||
                       Chip::kId == physics::BackEndId::LoomGfx1201);

/// Zero-overhead CRTP hardware RT kernel & acceleration-structure manager for `LoomWorldRenderer`.
template <typename Chip>
class LoomRtSupport {
public:
    explicit LoomRtSupport(Chip& chip) : chip_(chip) {}
    ~LoomRtSupport() { release(); }
    LoomRtSupport(const LoomRtSupport&) = delete;
    LoomRtSupport& operator=(const LoomRtSupport&) = delete;

    void load_kernels() {
        if constexpr (HasMetalRtAccel<Chip>) {
            if (!chip_.has_hardware_rt()) { return; }
            prez_rt_ = chip_.load("LoomPreZRt");
            prez_hilly_rt_ = chip_.load("LoomPreZHillyRt");
            edge_rt_ = chip_.load("LoomEdgeResolveRt");
            shadow_rt_ = chip_.load("LoomShadowDepthRt");
            full_rt_ = chip_.load("LoomTraceFullRt");
            edge_aa_rt_ = chip_.load("LoomEdgeAaRt");
        } else if constexpr (HasAmdHwBvh<Chip>) {
            prez_rt_ = chip_.load("LoomPreZAmdRt");
            prez_hilly_rt_ = chip_.load("LoomPreZHillyAmdRt");
            edge_rt_ = chip_.load("LoomEdgeResolveAmdRt");
            shadow_rt_ = chip_.load("LoomShadowDepthAmdRt");
        }
    }

    [[nodiscard]] bool kernels_ready() const {
        return prez_rt_ != physics::KernelId::None && edge_rt_ != physics::KernelId::None;
    }

    [[nodiscard]] bool active() const { return kernels_ready() && tlas_ready_; }

    [[nodiscard]] physics::KernelId prez_kernel(bool is_hilly) const {
        return (is_hilly && prez_hilly_rt_ != physics::KernelId::None) ? prez_hilly_rt_ : prez_rt_;
    }
    [[nodiscard]] physics::KernelId edge_kernel() const { return edge_rt_; }
    [[nodiscard]] physics::KernelId shadow_kernel() const { return shadow_rt_; }
    [[nodiscard]] physics::KernelId full_kernel() const { return full_rt_; }
    [[nodiscard]] physics::KernelId edge_aa_kernel() const { return edge_aa_rt_; }
    [[nodiscard]] const physics::ChipMemory& tlas_mem() const { return rt_tlas_mem_; }
    [[nodiscard]] const physics::ChipMemory& shadow_tlas_mem() const {
        if constexpr (HasAmdHwBvh<Chip>) { return amd_sh_tlas_mem_; }
        return rt_tlas_mem_;
    }
    [[nodiscard]] const physics::ChipMemory& blas_mem(const physics::ChipMemory& sw_blas) const {
        if constexpr (HasAmdHwBvh<Chip>) { return amd_blas_mem_; }
        return sw_blas;
    }

    /// Rebuilds/updates hardware BLAS and stamps `LoomInstance::rot_row0[3]` with AMD BLAS root ptrs.
    template <typename Pool>
    void sync_blas(Pool& pool) {
        if (!kernels_ready()) { return; }
        if constexpr (HasMetalRtAccel<Chip>) {
            blas_ready_ = chip_.sync_rt_blas(pool.tris, pool.blas_slices);
        } else if constexpr (HasAmdHwBvh<Chip>) {
            amd_blas_bytes_.clear();
            amd_blas_roots_.clear();
            for (const auto& sl : pool.blas_node_slices) {
                const auto span = std::span<const ThreadedNode>{
                    pool.blas_nodes.data() + static_cast<std::size_t>(sl.first),
                    static_cast<std::size_t>(sl.second)};
                const std::uint32_t root = LoomAmdBvh4::append_blas(span, pool.tris, amd_blas_bytes_);
                amd_blas_roots_.emplace(sl.first, root);
            }
            blas_ready_ = upload_bytes(amd_blas_mem_, amd_blas_bytes_);
        }
    }

    /// Rebuilds/updates hardware TLAS (and shadow BVH4 TLAS on AMD) when instances change.
    template <typename Pool>
    void sync_tlas(Pool& pool) {
        tlas_ready_ = false;
        if (!kernels_ready() || !blas_ready_ || pool.instances.empty()) { return; }
        if constexpr (HasMetalRtAccel<Chip>) {
            rt_tlas_mem_ = chip_.sync_rt_tlas(pool.rt_instances);
            tlas_ready_ = rt_tlas_mem_.data != nullptr;
        } else if constexpr (HasAmdHwBvh<Chip>) {
            for (auto& inst : pool.instances) {
                const auto it = amd_blas_roots_.find(inst.blas_node_offset);
                const std::uint32_t root = it != amd_blas_roots_.end() ? it->second : LoomAmdBvh4::kInvalidNode;
                inst.rot_row0[3] = LoomBvhBuilder::bit_as_float(static_cast<std::int32_t>(root));
            }
            amd_tlas_bytes_.clear();
            const auto pspan = std::span<const ThreadedNode>{
                pool.tlas_nodes.data(), static_cast<std::size_t>(pool.primary_tlas_count)};
            static_cast<void>(LoomAmdBvh4::append_tlas(pspan, amd_tlas_bytes_));
            amd_sh_tlas_bytes_.clear();
            if (pool.shadow_tlas_count > 0) {
                const auto sspan = std::span<const ThreadedNode>{
                    pool.tlas_nodes.data() + static_cast<std::size_t>(pool.shadow_tlas_offset),
                    static_cast<std::size_t>(pool.shadow_tlas_count)};
                static_cast<void>(LoomAmdBvh4::append_tlas(sspan, amd_sh_tlas_bytes_));
            }
            const bool ok_p = upload_bytes(rt_tlas_mem_, amd_tlas_bytes_);
            const bool ok_s = upload_bytes(amd_sh_tlas_mem_, amd_sh_tlas_bytes_);
            tlas_ready_ = ok_p && ok_s;
        }
    }

    void release() {
        if constexpr (HasAmdHwBvh<Chip>) {
            for (auto* m : {&rt_tlas_mem_, &amd_sh_tlas_mem_, &amd_blas_mem_}) {
                if (m->data) { chip_.give_back(*m); *m = {}; }
            }
        }
    }

private:
    bool upload_bytes(physics::ChipMemory& mem, std::span<const std::uint8_t> bytes) {
        const std::size_t need = std::max<std::size_t>(128U, bytes.size());
        if (mem.bytes < need) {
            if (mem.data) { chip_.give_back(mem); mem = {}; }
            mem = chip_.take(need, physics::MemoryUse::FromProcessor);
            if (!mem.data) { return false; }
        }
        if (!bytes.empty()) { std::memcpy(mem.data, bytes.data(), bytes.size()); }
        return true;
    }

    Chip& chip_;
    physics::KernelId prez_rt_ = physics::KernelId::None;
    physics::KernelId prez_hilly_rt_ = physics::KernelId::None;
    physics::KernelId edge_rt_ = physics::KernelId::None;
    physics::KernelId shadow_rt_ = physics::KernelId::None;
    physics::KernelId full_rt_ = physics::KernelId::None;
    physics::KernelId edge_aa_rt_ = physics::KernelId::None;
    physics::ChipMemory rt_tlas_mem_{};
    physics::ChipMemory amd_sh_tlas_mem_{};
    physics::ChipMemory amd_blas_mem_{};
    std::vector<std::uint8_t> amd_blas_bytes_, amd_tlas_bytes_, amd_sh_tlas_bytes_;
    std::unordered_map<std::int32_t, std::uint32_t> amd_blas_roots_;
    bool blas_ready_ = false, tlas_ready_ = false;
};

}  // namespace vw::loom_render
