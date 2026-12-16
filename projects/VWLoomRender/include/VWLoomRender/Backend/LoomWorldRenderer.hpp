#pragma once

#include <VWLoomRender/Scene/LoomScenePool.hpp>
#include <VWLoomRender/Scene/LoomSceneTypes.hpp>
#include <VWPhysics/Backends/Loom/IChip.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <span>
#include <string_view>

namespace vw::loom_render {

/// CRTP 100% Loom GPU Compute 3D World Renderer over `vw::physics::IChip<Chip>`.
/// Runs identical `.loom` compute machine code on Apple M5 (`apple10`), AMD Strix Halo
/// (`gfx1151`, zero Vulkan), and AMD RDNA 4 (`gfx1201`, zero Vulkan).
template <typename Chip>
class LoomWorldRenderer {
public:
    static constexpr std::size_t kFrameSlots = 3U;
    static constexpr std::size_t kMaxEyes = 2U;

    explicit LoomWorldRenderer(Chip& chip) : chip_(chip) {}
    ~LoomWorldRenderer() { release_all(); }

    LoomWorldRenderer(const LoomWorldRenderer&) = delete;
    LoomWorldRenderer& operator=(const LoomWorldRenderer&) = delete;

    [[nodiscard]] bool load_kernel(std::string_view name = "LoomWorldTrace") {
        kernel_ = chip_.load(name);
        quant_kernel_ = chip_.load("LoomWorldTraceQ");
        clear_kernel_ = chip_.load("LoomTileClear");
        bin_kernel_ = chip_.load("LoomTileBin");
        return kernel_ != physics::KernelId::None;
    }

    [[nodiscard]] BlasHandle add_model(const scan::Model& model, bool keep_origin = true) {
        return pool_.add_model(model, keep_origin);
    }
    [[nodiscard]] BlasHandle add_mesh(std::span<const physics::Real3> pts, std::span<const std::uint32_t> idx,
                                      std::span<const std::uint32_t> tags, std::span<const std::string_view> names,
                                      bool keep_origin = false) {
        return pool_.add_mesh(pts, idx, tags, names, keep_origin);
    }
    [[nodiscard]] BlasHandle add_primitive(things::Shape shape, TriColor color = {0.65F, 0.68F, 0.72F, 0.25F}) {
        return pool_.add_primitive(shape, color);
    }
    void set_instances(std::span<const InstanceSpec> specs, const std::array<float, 3>& focus = {0.0F, 0.0F, 0.0F},
                       const std::array<float, 3>& sun_dir = {0.5F, 0.7F, 0.5F}, float ground_y = 0.0F) {
        pool_.set_instances(specs, focus, sun_dir, ground_y);
    }
    void set_terrain_grid(std::span<const float> heights, std::int32_t side) { pool_.set_terrain_grid(heights, side); }

    /// Prepares GPU buffers for `eye_count` eyes into ping-pong frame `slot` (0 or 1).
    [[nodiscard]] bool prepare_frame(std::int32_t w, std::int32_t h, std::size_t eye_count, std::size_t slot) {
        if (kernel_ == physics::KernelId::None || w <= 0 || h <= 0 || eye_count == 0U || eye_count > kMaxEyes) { return false; }
        return sync_gpu_buffers(w, h, eye_count, slot % kFrameSlots);
    }

    /// Enqueues GPU screen-space tile binning + `LoomWorldTrace` for `eye_index` into `slot`.
    void submit_eye(const RenderCamera& cam, std::size_t eye_index, std::size_t slot) {
        const std::size_t s = slot % kFrameSlots, ci = s * kMaxEyes + (eye_index % kMaxEyes);
        const std::int32_t btx = (cam.width + kBinTileSize - 1) / kBinTileSize;
        const std::int32_t bty = (cam.height + kBinTileSize - 1) / kBinTileSize;
        const bool can_bin = (clear_kernel_ != physics::KernelId::None) && (bin_kernel_ != physics::KernelId::None) &&
                             (cam.render_flags & kRenderFlagTileBinning) != 0 && !pool_.instances.empty();
        RenderCamera stamped = cam;
        stamped.tlas_count = pool_.primary_tlas_count;
        stamped.terrain_side = pool_.terrain_side;
        stamped.terrain_bounds[0] = pool_.terrain_min_y;
        stamped.terrain_bounds[1] = pool_.terrain_max_y;
        stamped.shadow_tlas_offset = pool_.shadow_tlas_offset;
        stamped.shadow_tlas_count = pool_.shadow_tlas_count;
        stamped.inst_count = static_cast<std::int32_t>(pool_.instances.size());
        stamped.render_flags = can_bin ? cam.render_flags : (cam.render_flags & ~kRenderFlagTileBinning);
        stamped.pixel_offset = static_cast<std::int32_t>(eye_index) * cam.width * cam.height;
        stamped.tiles_x = btx;
        stamped.tiles_y = bty;
        stamped.quant_ready = pool_.quant_ready ? 1 : 0;
        stamped.q_origin = pool_.q_origin; stamped.q_scale = pool_.q_scale;
        stamped.q_sh_origin = pool_.q_sh_origin; stamped.q_sh_scale = pool_.q_sh_scale;
        std::memcpy(cam_mem_[ci].data, &stamped, sizeof(RenderCamera));

        if (can_bin) {
            const std::array<physics::ChipMemory, 2> c_args{cam_mem_[ci], tile_counts_mem_[s]};
            chip_.launch(clear_kernel_, c_args, static_cast<std::size_t>(btx * bty + 1), physics::Order::AfterAll);
            const std::array<physics::ChipMemory, 4> b_args{cam_mem_[ci], inst_aabb_mem_, tile_counts_mem_[s], tile_lists_mem_[s]};
            chip_.launch(bin_kernel_, b_args, pool_.instances.size(), physics::Order::AfterAll);
        }
        const std::array<physics::ChipMemory, 12> args{
            cam_mem_[ci], tlas_mem_, inst_mem_, blas_mem_, tris_mem_, colors_mem_,
            terrain_mem_, pixels_mem_[s], inst_aabb_mem_, tile_counts_mem_[s], tile_lists_mem_[s], qtlas_mem_};
        const bool want_q = (cam.render_flags & kRenderFlagCompactBvh) != 0 && pool_.quant_ready && quant_kernel_ != physics::KernelId::None;
        const auto tx = static_cast<std::uint32_t>((cam.width + 7) / 8), ty = static_cast<std::uint32_t>((cam.height + 7) / 8);
        chip_.launch_groups(want_q ? quant_kernel_ : kernel_, args, {tx * ty, physics::kGroupLanes}, physics::Order::AfterAll);
    }

    void send() { chip_.send(); }
    [[nodiscard]] bool finish(double& gpu_ms) {
        if (!chip_.finish()) { return false; }
        gpu_ms = chip_.milliseconds();
        return true;
    }

    /// Blocking single-eye convenience entry point (used by `vw_loom_world_bench` on Apple & AMD).
    [[nodiscard]] bool render(const RenderCamera& cam, double& gpu_ms) {
        if (!prepare_frame(cam.width, cam.height, 1U, 0U)) { return false; }
        submit_eye(cam, 0U, 0U);
        send();
        return finish(gpu_ms);
    }

    [[nodiscard]] const physics::ChipMemory& pixels_memory(std::size_t slot = 0U) const { return pixels_mem_[slot % kFrameSlots]; }
    [[nodiscard]] const std::uint32_t* pixels(std::size_t slot = 0U) const { return static_cast<const std::uint32_t*>(pixels_mem_[slot % kFrameSlots].data); }
    [[nodiscard]] std::size_t blas_node_count() const { return pool_.blas_nodes.size(); }
    [[nodiscard]] std::size_t tlas_node_count() const { return static_cast<std::size_t>(pool_.primary_tlas_count); }
    [[nodiscard]] std::size_t shadow_tlas_node_count() const { return static_cast<std::size_t>(pool_.shadow_tlas_count); }
    [[nodiscard]] std::size_t triangle_count() const { return pool_.tris.size(); }

private:
    template <typename T>
    [[nodiscard]] bool ensure_upload(physics::ChipMemory& mem, std::span<const T> items,
                                     physics::MemoryUse use = physics::MemoryUse::FromProcessor) {
        const std::size_t bytes = std::max<std::size_t>(64U, items.size_bytes());
        if (mem.bytes < bytes) {
            if (mem.data) { chip_.give_back(mem); mem = {}; }
            mem = chip_.take(bytes, use);
            if (!mem.data) { return false; }
        }
        if (!items.empty()) { std::memcpy(mem.data, items.data(), items.size_bytes()); }
        return true;
    }

    [[nodiscard]] bool ensure_size(physics::ChipMemory& mem, std::size_t bytes, physics::MemoryUse use) {
        if (mem.bytes >= bytes && mem.data) { return true; }
        if (mem.data) { chip_.give_back(mem); mem = {}; }
        mem = chip_.take(std::max<std::size_t>(64U, bytes), use);
        return mem.data != nullptr;
    }

    [[nodiscard]] bool sync_gpu_buffers(std::int32_t w, std::int32_t h, std::size_t eye_count, std::size_t slot) {
        if ((pool_.blas_dirty || pool_.tlas_dirty || pool_.terrain_dirty) && !chip_.is_idle()) {
            static_cast<void>(chip_.finish());
        }
        for (auto& cm : cam_mem_) { if (!ensure_size(cm, sizeof(RenderCamera), physics::MemoryUse::FromProcessor)) { return false; } }
        if (pool_.blas_dirty || !blas_mem_.data) {
            if (!ensure_upload(blas_mem_, std::span<const ThreadedNode>{pool_.blas_nodes}) ||
                !ensure_upload(tris_mem_, std::span<const physics::MeshTriangle>{pool_.tris}) ||
                !ensure_upload(colors_mem_, std::span<const TriColor>{pool_.colors})) { return false; }
            pool_.blas_dirty = false;
        }
        if (pool_.tlas_dirty || !tlas_mem_.data) {
            if (!ensure_upload(tlas_mem_, std::span<const ThreadedNode>{pool_.tlas_nodes}) ||
                !ensure_upload(inst_mem_, std::span<const LoomInstance>{pool_.instances}) ||
                !ensure_upload(inst_aabb_mem_, std::span<const InstanceAabb>{pool_.inst_aabbs}) ||
                !ensure_upload(qtlas_mem_, std::span<const QuantizedNode>{pool_.qtlas_nodes})) { return false; }
            pool_.tlas_dirty = false;
        }
        if (pool_.terrain_dirty || !terrain_mem_.data) {
            if (!ensure_upload(terrain_mem_, std::span<const float>{pool_.terrain})) { return false; }
            pool_.terrain_dirty = false;
        }
        const std::size_t ntiles = static_cast<std::size_t>((w + kBinTileSize - 1) / kBinTileSize) *
                                   static_cast<std::size_t>((h + kBinTileSize - 1) / kBinTileSize);
        return ensure_size(tile_counts_mem_[slot], (ntiles + 1U) * sizeof(std::int32_t), physics::MemoryUse::OnlyChip) &&
               ensure_size(tile_lists_mem_[slot], (ntiles + 1U) * static_cast<std::size_t>(kMaxTileRefs) * sizeof(std::int32_t), physics::MemoryUse::OnlyChip) &&
               ensure_size(pixels_mem_[slot], static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * eye_count * 4U, physics::MemoryUse::ToProcessor);
    }

    void release_all() {
        for (auto& m : cam_mem_) { if (m.data) { chip_.give_back(m); m = {}; } }
        for (auto& m : pixels_mem_) { if (m.data) { chip_.give_back(m); m = {}; } }
        for (auto& m : tile_counts_mem_) { if (m.data) { chip_.give_back(m); m = {}; } }
        for (auto& m : tile_lists_mem_) { if (m.data) { chip_.give_back(m); m = {}; } }
        for (auto* m : {&tlas_mem_, &inst_mem_, &blas_mem_, &tris_mem_, &colors_mem_, &terrain_mem_,
                        &inst_aabb_mem_, &qtlas_mem_}) {
            if (m->data) { chip_.give_back(*m); *m = {}; }
        }
    }

    Chip& chip_;
    LoomScenePool pool_;
    physics::KernelId kernel_ = physics::KernelId::None, quant_kernel_ = physics::KernelId::None;
    physics::KernelId clear_kernel_ = physics::KernelId::None, bin_kernel_ = physics::KernelId::None;
    std::array<physics::ChipMemory, kFrameSlots * kMaxEyes> cam_mem_{};
    std::array<physics::ChipMemory, kFrameSlots> pixels_mem_{}, tile_counts_mem_{}, tile_lists_mem_{};
    physics::ChipMemory tlas_mem_{}, inst_mem_{}, blas_mem_{}, tris_mem_{}, colors_mem_{}, terrain_mem_{};
    physics::ChipMemory inst_aabb_mem_{}, qtlas_mem_{};
};

}  // namespace vw::loom_render
