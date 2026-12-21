#pragma once

#include <VWLoomRender/Backend/LoomRtSupport.hpp>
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
template <typename Chip>
class LoomWorldRenderer {
public:
    static constexpr std::size_t kFrameSlots = 3U;
    static constexpr std::size_t kMaxEyes = 2U;

    explicit LoomWorldRenderer(Chip& chip) : chip_(chip), rt_(chip) {}
    ~LoomWorldRenderer() { release_all(); }
    LoomWorldRenderer(const LoomWorldRenderer&) = delete;
    LoomWorldRenderer& operator=(const LoomWorldRenderer&) = delete;

    [[nodiscard]] bool load_kernel(std::string_view name = "LoomWorldTrace") {
        kernel_ = chip_.load(name); hilly_kernel_ = chip_.load("LoomWorldTraceHilly");
        find_edges_kernel_ = chip_.load("LoomFindEdges"); edge2_kernel_ = chip_.load("LoomEdge2Prim");
        edge_kernel_ = chip_.load("LoomEdgeResolve"); edge_q_kernel_ = chip_.load("LoomEdgeResolveQ");
        shadow_kernel_ = chip_.load("LoomShadowDepth"); cloud_kernel_ = chip_.load("LoomBakeClouds");
        prez_kernel_ = chip_.load("LoomPreZ"); prez_hilly_kernel_ = chip_.load("LoomPreZHilly");
        rt_.load_kernels();
        return kernel_ != physics::KernelId::None && edge_kernel_ != physics::KernelId::None &&
               find_edges_kernel_ != physics::KernelId::None && edge2_kernel_ != physics::KernelId::None;
    }
    [[nodiscard]] bool has_hardware_rt() const { return rt_.kernels_ready(); }

    [[nodiscard]] std::int32_t add_model_texture(std::span<const std::uint32_t> rgba8) { return pool_.add_model_texture(rgba8); }
    [[nodiscard]] BlasHandle add_model(const scan::Model& m, bool keep_origin = true,
                                       std::span<const std::pair<std::int32_t, std::int32_t>> pics = {}) { return pool_.add_model(m, keep_origin, pics); }
    [[nodiscard]] BlasHandle add_mesh(std::span<const physics::Real3> pts, std::span<const std::uint32_t> idx,
                                      std::span<const std::uint32_t> tags, std::span<const std::string_view> names,
                                      bool keep_origin = false, std::span<const std::array<float, 4>> tri_colors = {},
                                      std::span<const std::array<float, 2>> uvs = {}, std::int32_t tex_off = 0, std::int32_t tex_side = 0) {
        return pool_.add_mesh(pts, idx, tags, names, keep_origin, tri_colors, uvs, tex_off, tex_side);
    }
    [[nodiscard]] BlasHandle add_primitive(things::Shape shape, TriColor color = {0.65F, 0.68F, 0.72F, 0.25F}) { return pool_.add_primitive(shape, color); }
    void set_instances(std::span<const InstanceSpec> specs, const std::array<float, 3>& focus = {0.0F, 0.0F, 0.0F},
                       const std::array<float, 3>& sun_dir = {0.5F, 0.7F, 0.5F}, float ground_y = 0.0F) { pool_.set_instances(specs, focus, sun_dir, ground_y); }
    void set_terrain_grid(std::span<const float> heights, std::int32_t side) { pool_.set_terrain_grid(heights, side); }
    [[nodiscard]] bool set_ground_atlas(std::span<const std::uint32_t> rgba8_mips, std::int32_t base_size) {
        if (rgba8_mips.empty() || base_size <= 0) { ground_tex_size_ = 0; return false; }
        if (!ensure_upload(ground_atlas_mem_, rgba8_mips, physics::MemoryUse::FromProcessor)) { return false; }
        ground_tex_size_ = base_size;
        return true;
    }
    [[nodiscard]] bool prepare_frame(std::int32_t w, std::int32_t h, std::size_t eye_count, std::size_t slot) {
        if (kernel_ == physics::KernelId::None || w <= 0 || h <= 0 || eye_count == 0U || eye_count > kMaxEyes) { return false; }
        return sync_gpu_buffers(w, h, eye_count, slot % kFrameSlots);
    }
    void set_eye_foveation(std::size_t eye_index, std::size_t slot, std::span<const float> ndcx, std::span<const float> ndcy) {
        const auto& cm = cam_mem_[(slot % kFrameSlots) * kMaxEyes + (eye_index % kMaxEyes)];
        if (!cm.data || cm.bytes < kFoveaLutByteOffset + (ndcx.size() + ndcy.size()) * sizeof(float)) { return; }
        auto* d = static_cast<char*>(cm.data) + kFoveaLutByteOffset;
        if (!ndcx.empty()) { std::memcpy(d, ndcx.data(), ndcx.size_bytes()); }
        if (!ndcy.empty()) { std::memcpy(d + ndcx.size_bytes(), ndcy.data(), ndcy.size_bytes()); }
    }

    /// Enqueues cached GPU shadow map + half-res `LoomPreZ` + exact full-res `LoomWorldTrace`.
    void submit_eye(const RenderCamera& cam, std::size_t eye_index, std::size_t slot) {
        const std::size_t s = slot % kFrameSlots, ci = s * kMaxEyes + (eye_index % kMaxEyes);
        const std::int32_t cell_w = (cam.width + 1) / 2, cell_h = (cam.height + 3) / 4;
        const std::int32_t pre_w = cell_w + 1, pre_h = cell_h + 1;
        const bool has_objs = pool_.primary_tlas_count > 0 && !pool_.instances.empty();
        const bool is_hilly = pool_.terrain_side > 0 && (pool_.terrain_max_y - pool_.terrain_min_y) >= 0.05F && hilly_kernel_ != physics::KernelId::None;
        const bool can_prez = (has_objs || is_hilly) && prez_kernel_ != physics::KernelId::None && (cam.render_flags & kRenderFlagTileBinning) != 0;
        const bool can_sh = shadow_kernel_ != physics::KernelId::None && (cam.render_flags & kRenderFlagShadowMap) != 0 &&
                            pool_.shadow_tlas_count > 0 && shadow_depth_mem_.data != nullptr;
        const bool can_cl = cloud_kernel_ != physics::KernelId::None && cloud_map_mem_.data != nullptr;
        if (can_cl && eye_index == 0U) {
            const float cov = cam.cloud_params[0] > 0.0F ? cam.cloud_params[0] : cam.terrain_bounds[2], chg = cam.cloud_params[1];
            const float sdot = cam.sun[0] * cl_sun_[0] + cam.sun[1] * cl_sun_[1] + cam.sun[2] * cl_sun_[2];
            if (cloud_dirty_ || cam.cloud_seed != cl_seed_ || std::fabs(cov - cl_cover_) > 0.005F || std::fabs(chg - cl_change_) > 0.02F || sdot < 0.999F) {
                cl_seed_ = cam.cloud_seed; cl_cover_ = cov; cl_change_ = chg; cl_sun_ = {cam.sun[0], cam.sun[1], cam.sun[2]};
                CloudBakeParams cp{kCloudMapSize, cam.cloud_seed, cov, chg, {cam.sun[0], cam.sun[1], cam.sun[2], 0.0F}, {}};
                std::memcpy(cloud_cam_mem_.data, &cp, sizeof(CloudBakeParams));
                const std::array<physics::ChipMemory, 2> c_args{cloud_cam_mem_, cloud_map_mem_};
                chip_.launch_groups(cloud_kernel_, c_args, {static_cast<std::uint32_t>((kCloudMapSize / 8) * (kCloudMapSize / 8)), physics::kGroupLanes}, physics::Order::AfterAll);
                cloud_dirty_ = false;
            }
        }
        const bool use_hw_rt = (cam.render_flags & kRenderFlagHardwareRt) != 0 && rt_.active();
        if (can_sh && eye_index == 0U) {
            const float dx = cam.pos[0] - sh_center_[0], dy = cam.pos[1] - sh_center_[1], dz = cam.pos[2] - sh_center_[2];
            const float sdot = cam.sun[0] * sh_sun_[0] + cam.sun[1] * sh_sun_[1] + cam.sun[2] * sh_sun_[2];
            if (shadow_dirty_ || (dx * dx + dy * dy + dz * dz) > 64.0F || sdot < 0.99999F) {
                sh_center_ = {cam.pos[0], cam.pos[1], cam.pos[2]}; sh_sun_ = {cam.sun[0], cam.sun[1], cam.sun[2]};
                ShadowCamera scam{};
                LoomScenePool::build_shadow_basis(sh_center_, sh_sun_, kShadowMapSize, pool_.shadow_tlas_offset, pool_.shadow_tlas_count, scam, sh_right_, sh_up_, sh_fwd_);
                std::memcpy(shadow_cam_mem_.data, &scam, sizeof(ShadowCamera));
                const bool rt_sh = use_hw_rt && rt_.shadow_kernel() != physics::KernelId::None;
                const std::array<physics::ChipMemory, 6> sh_args{shadow_cam_mem_, rt_sh ? rt_.shadow_tlas_mem() : tlas_mem_, inst_mem_, rt_sh ? rt_.blas_mem(blas_mem_) : blas_mem_, tris_mem_, shadow_depth_mem_};
                chip_.launch_groups(rt_sh ? rt_.shadow_kernel() : shadow_kernel_, sh_args, {static_cast<std::uint32_t>((kShadowMapSize / 16) * (kShadowMapSize / 8)), physics::kGroupLanes}, physics::Order::AfterAll);
                shadow_dirty_ = false;
            }
        }
        RenderCamera stamped = cam;
        stamped.tlas_count = pool_.primary_tlas_count; stamped.terrain_side = pool_.terrain_side;
        stamped.fwd[3] = 1.0F / static_cast<float>(std::max(1, cam.width)); stamped.sky_zenith[3] = 1.0F / std::max(1.0F, cam.sky_horizon[3]);
        stamped.terrain_bounds[0] = pool_.terrain_min_y; stamped.terrain_bounds[1] = pool_.terrain_max_y; stamped.terrain_bounds[3] = 1.0F / static_cast<float>(std::max(1, cam.height));
        stamped.shadow_tlas_offset = pool_.shadow_tlas_offset; stamped.shadow_tlas_count = pool_.shadow_tlas_count;
        stamped.inst_count = static_cast<std::int32_t>(pool_.instances.size());
        stamped.render_flags = can_prez ? cam.render_flags : (cam.render_flags & ~kRenderFlagTileBinning);
        stamped.pixel_offset = static_cast<std::int32_t>(eye_index) * cam.width * cam.height;
        stamped.tiles_x = pre_w; stamped.tiles_y = pre_h; stamped.quant_ready = pool_.quant_ready ? 1 : 0;
        stamped.q_origin = pool_.q_origin; stamped.q_scale = pool_.q_scale; stamped.q_sh_origin = pool_.q_sh_origin; stamped.q_sh_scale = pool_.q_sh_scale;
        stamped.sh_right = sh_right_; stamped.sh_up = sh_up_; stamped.sh_fwd = sh_fwd_;
        stamped.shadow_side = can_sh ? kShadowMapSize : 0; stamped.cloud_side = can_cl ? kCloudMapSize : 0; stamped.ground_tex_size = ground_tex_size_;
        if (stamped.cloud_params[0] <= 0.0F && cam.terrain_bounds[2] > 0.0F) { stamped.cloud_params[0] = cam.terrain_bounds[2]; }
        if (stamped.cloud_params[2] <= 0.0F) { stamped.cloud_params[2] = 1.0F / kCloudPeriodMetres; }
        std::memcpy(cam_mem_[ci].data, &stamped, sizeof(RenderCamera));

        const auto tx = static_cast<std::uint32_t>((cam.width + 7) / 8), ty = static_cast<std::uint32_t>((cam.height + 7) / 8);
        const auto ptx = static_cast<std::uint32_t>((pre_w + 7) / 8), pty = static_cast<std::uint32_t>((pre_h + 7) / 8);
        const auto ftx = static_cast<std::uint32_t>((cell_w + 7) / 8), fty = static_cast<std::uint32_t>((cell_h + 7) / 8);
        const std::array<physics::ChipMemory, 10> trace_args{cam_mem_[ci], inst_mem_, colors_mem_, terrain_mem_, pixels_mem_[s], inst_aabb_mem_, pre_inst_mem_, shadow_depth_mem_, cloud_map_mem_, ground_atlas_mem_};
        const bool run_split = has_objs || can_prez, rt_now = has_objs && use_hw_rt;
        if (rt_now && rt_.full_kernel() != physics::KernelId::None) {
            const std::array<physics::ChipMemory, 13> f_args{cam_mem_[ci], rt_.tlas_mem(), inst_mem_, tris_mem_, colors_mem_, terrain_mem_, pixels_mem_[s], pre_inst_mem_, shadow_depth_mem_, cloud_map_mem_, ground_atlas_mem_, tri_uvs_mem_, model_atlas_mem_};
            chip_.launch_groups(rt_.full_kernel(), f_args, {tx * ty, physics::kGroupLanes}, physics::Order::AfterAll);
            if (rt_.edge_aa_kernel() != physics::KernelId::None) { chip_.launch_groups(rt_.edge_aa_kernel(), f_args, {tx * ty, physics::kGroupLanes}, physics::Order::AfterAll); }
            return;
        }
        if (run_split) {
            const auto& active_tlas = rt_now ? rt_.tlas_mem() : tlas_mem_, &active_blas = rt_now ? rt_.blas_mem(blas_mem_) : blas_mem_;
            const std::array<physics::ChipMemory, 9> p_args{cam_mem_[ci], active_tlas, inst_mem_, active_blas, tris_mem_, terrain_mem_, pre_inst_mem_, edge_list_mem_, fast2_list_mem_};
            const auto pk = rt_now ? rt_.prez_kernel(is_hilly) : ((is_hilly && prez_hilly_kernel_ != physics::KernelId::None) ? prez_hilly_kernel_ : prez_kernel_);
            chip_.launch_groups(pk, p_args, {can_prez ? (ptx * pty) : 1U, physics::kGroupLanes}, physics::Order::AfterAll);
            const std::array<physics::ChipMemory, 5> f_args{cam_mem_[ci], pre_inst_mem_, inst_aabb_mem_, edge_list_mem_, fast2_list_mem_};
            chip_.launch_groups(find_edges_kernel_, f_args, {ftx * fty, physics::kGroupLanes}, physics::Order::AfterAll);
            const auto max_eg = static_cast<std::uint32_t>((cell_w * cell_h * 8 + 63) / 64), eg = std::min<std::uint32_t>(1024U, max_eg);
            const std::array<physics::ChipMemory, 9> e2_args{cam_mem_[ci], inst_mem_, colors_mem_, pixels_mem_[s], inst_aabb_mem_, fast2_list_mem_, shadow_depth_mem_, cloud_map_mem_, ground_atlas_mem_};
            const std::array<physics::ChipMemory, 16> e_args{cam_mem_[ci], active_tlas, inst_mem_, active_blas, tris_mem_, colors_mem_, terrain_mem_, pixels_mem_[s], inst_aabb_mem_, edge_list_mem_, qtlas_mem_, shadow_depth_mem_, cloud_map_mem_, ground_atlas_mem_, tri_uvs_mem_, model_atlas_mem_};
            const bool want_q = !rt_now && has_objs && (cam.render_flags & kRenderFlagCompactBvh) != 0 && pool_.quant_ready && edge_q_kernel_ != physics::KernelId::None;
            const auto e_wg = rt_now ? std::min<std::uint32_t>(8192U, max_eg) : eg;
            chip_.launch_groups(rt_now ? rt_.edge_kernel() : (want_q ? edge_q_kernel_ : edge_kernel_), e_args, {e_wg, physics::kGroupLanes}, physics::Order::AfterAll);
            if (has_objs) { chip_.launch_groups(edge2_kernel_, e2_args, {eg, physics::kGroupLanes}, physics::Order::Beside); }
        }
        chip_.launch_groups((!run_split && is_hilly) ? hilly_kernel_ : kernel_, trace_args, {tx * ty, physics::kGroupLanes}, run_split ? physics::Order::Beside : physics::Order::AfterAll);
    }

    void send() { chip_.send(); }
    [[nodiscard]] bool finish(double& gpu_ms) { if (!chip_.finish()) { return false; } gpu_ms = chip_.milliseconds(); return true; }
    [[nodiscard]] bool render(const RenderCamera& cam, double& gpu_ms) { if (!prepare_frame(cam.width, cam.height, 1U, 0U)) { return false; } submit_eye(cam, 0U, 0U); send(); return finish(gpu_ms); }
    [[nodiscard]] const physics::ChipMemory& pixels_memory(std::size_t slot = 0U) const { return pixels_mem_[slot % kFrameSlots]; }
    [[nodiscard]] const std::uint32_t* pixels(std::size_t slot = 0U) const { return static_cast<const std::uint32_t*>(pixels_mem_[slot % kFrameSlots].data); }
    [[nodiscard]] std::size_t blas_node_count() const { return pool_.blas_nodes.size(); }
    [[nodiscard]] std::size_t tlas_node_count() const { return static_cast<std::size_t>(pool_.primary_tlas_count); }
    [[nodiscard]] std::size_t shadow_tlas_node_count() const { return static_cast<std::size_t>(pool_.shadow_tlas_count); }
    [[nodiscard]] std::size_t triangle_count() const { return pool_.tris.size(); }
private:
    friend class LoomPassProfiler;
    template <typename T>
    [[nodiscard]] bool ensure_upload(physics::ChipMemory& mem, std::span<const T> items, physics::MemoryUse use = physics::MemoryUse::FromProcessor) {
        const std::size_t bytes = std::max<std::size_t>(64U, items.size_bytes());
        if (mem.bytes < bytes) { if (mem.data) { chip_.give_back(mem); mem = {}; } mem = chip_.take(bytes, use); if (!mem.data) { return false; } }
        if (!items.empty()) { std::memcpy(mem.data, items.data(), items.size_bytes()); }
        return true;
    }
    [[nodiscard]] bool ensure_size(physics::ChipMemory& mem, std::size_t bytes, physics::MemoryUse use) {
        if (mem.bytes >= bytes && mem.data) { return true; }
        if (mem.data) { chip_.give_back(mem); mem = {}; }
        mem = chip_.take(std::max<std::size_t>(64U, bytes), use); return mem.data != nullptr;
    }

    [[nodiscard]] bool sync_gpu_buffers(std::int32_t w, std::int32_t h, std::size_t eye_count, std::size_t slot) {
        if ((pool_.blas_dirty || pool_.tlas_dirty || pool_.terrain_dirty) && !chip_.is_idle()) { static_cast<void>(chip_.finish()); }
        const std::size_t cam_b = kFoveaLutByteOffset + static_cast<std::size_t>(w + h) * sizeof(float);
        for (auto& cm : cam_mem_) { if (!ensure_size(cm, cam_b, physics::MemoryUse::FromProcessor)) { return false; } }
        if (pool_.blas_dirty || !blas_mem_.data) {
            if (!ensure_upload(blas_mem_, std::span<const ThreadedNode>{pool_.blas_nodes}) ||
                !ensure_upload(tris_mem_, std::span<const physics::MeshTriangle>{pool_.tris}) ||
                !ensure_upload(colors_mem_, std::span<const TriColor>{pool_.colors}) ||
                !ensure_upload(tri_uvs_mem_, std::span<const TriUv>{pool_.tri_uvs}) ||
                !ensure_upload(model_atlas_mem_, std::span<const std::uint32_t>{pool_.model_atlas})) { return false; }
            rt_.sync_blas(pool_);
            pool_.blas_dirty = false;
        }
        if (pool_.tlas_dirty || !tlas_mem_.data) {
            rt_.sync_tlas(pool_);
            if (!ensure_upload(tlas_mem_, std::span<const ThreadedNode>{pool_.tlas_nodes}) ||
                !ensure_upload(inst_mem_, std::span<const LoomInstance>{pool_.instances}) ||
                !ensure_upload(inst_aabb_mem_, std::span<const InstanceAabb>{pool_.inst_aabbs}) ||
                !ensure_upload(qtlas_mem_, std::span<const QuantizedNode>{pool_.qtlas_nodes})) { return false; }
            pool_.tlas_dirty = false; shadow_dirty_ = true;
        }
        if (pool_.terrain_dirty || !terrain_mem_.data) {
            if (!ensure_upload(terrain_mem_, std::span<const float>{pool_.terrain})) { return false; }
            pool_.terrain_dirty = false;
        }
        const std::size_t cw = static_cast<std::size_t>((w + 1) / 2), ch = static_cast<std::size_t>((h + 3) / 4);
        const std::size_t pre_px = std::max((cw + 1U) * (ch + 1U), static_cast<std::size_t>(w) * static_cast<std::size_t>(h));
        const std::size_t cell_px = cw * ch, ftiles = ((cw + 7U) / 8U) * ((ch + 7U) / 8U);
        const std::size_t sh_b = shadow_kernel_ != physics::KernelId::None ? static_cast<std::size_t>(kShadowMapSize) * kShadowMapSize * 2U : 64U;
        const std::size_t cl_b = cloud_kernel_ != physics::KernelId::None ? static_cast<std::size_t>(kCloudMapSize) * kCloudMapSize * 4U : 64U;
        return ensure_size(shadow_cam_mem_, sizeof(ShadowCamera), physics::MemoryUse::FromProcessor) &&
               ensure_size(shadow_depth_mem_, sh_b, physics::MemoryUse::OnlyChip) &&
               ensure_size(cloud_cam_mem_, sizeof(CloudBakeParams), physics::MemoryUse::FromProcessor) &&
               ensure_size(cloud_map_mem_, cl_b, physics::MemoryUse::OnlyChip) &&
               ensure_size(ground_atlas_mem_, 64U, physics::MemoryUse::FromProcessor) &&
               ensure_size(pre_inst_mem_, pre_px * sizeof(std::int32_t), physics::MemoryUse::OnlyChip) &&
               ensure_size(edge_list_mem_, (1U + cell_px + 2U * ftiles) * sizeof(std::uint32_t), physics::MemoryUse::OnlyChip) &&
               ensure_size(fast2_list_mem_, (2U + 2U * cell_px + 2U * ftiles) * sizeof(std::uint32_t), physics::MemoryUse::OnlyChip) &&
               ensure_size(pixels_mem_[slot], static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * eye_count * 4U, physics::MemoryUse::OnlyChip);
    }

    void release_all() {
        for (auto& m : cam_mem_) { if (m.data) { chip_.give_back(m); m = {}; } }
        for (auto& m : pixels_mem_) { if (m.data) { chip_.give_back(m); m = {}; } }
        for (auto* m : {&tlas_mem_, &inst_mem_, &blas_mem_, &tris_mem_, &colors_mem_, &tri_uvs_mem_, &model_atlas_mem_, &terrain_mem_, &inst_aabb_mem_, &qtlas_mem_, &shadow_cam_mem_, &shadow_depth_mem_, &cloud_cam_mem_, &cloud_map_mem_, &ground_atlas_mem_, &pre_inst_mem_, &edge_list_mem_, &fast2_list_mem_}) { if (m->data) { chip_.give_back(*m); *m = {}; } }
    }

    Chip& chip_;
    LoomRtSupport<Chip> rt_;
    LoomScenePool pool_;
    physics::KernelId kernel_ = physics::KernelId::None, hilly_kernel_ = physics::KernelId::None;
    physics::KernelId find_edges_kernel_ = physics::KernelId::None, edge2_kernel_ = physics::KernelId::None;
    physics::KernelId edge_kernel_ = physics::KernelId::None, edge_q_kernel_ = physics::KernelId::None;
    physics::KernelId shadow_kernel_ = physics::KernelId::None, cloud_kernel_ = physics::KernelId::None;
    physics::KernelId prez_kernel_ = physics::KernelId::None, prez_hilly_kernel_ = physics::KernelId::None;
    std::array<physics::ChipMemory, kFrameSlots * kMaxEyes> cam_mem_{};
    std::array<physics::ChipMemory, kFrameSlots> pixels_mem_{};
    physics::ChipMemory tlas_mem_{}, inst_mem_{}, blas_mem_{}, tris_mem_{}, colors_mem_{}, tri_uvs_mem_{}, model_atlas_mem_{}, terrain_mem_{};
    physics::ChipMemory inst_aabb_mem_{}, qtlas_mem_{}, shadow_cam_mem_{}, shadow_depth_mem_{}, cloud_cam_mem_{}, cloud_map_mem_{}, ground_atlas_mem_{};
    physics::ChipMemory pre_inst_mem_{}, edge_list_mem_{}, fast2_list_mem_{};
    std::array<float, 3> sh_center_{}, sh_sun_{}, cl_sun_{};
    std::array<float, 4> sh_right_{}, sh_up_{}, sh_fwd_{};
    std::uint32_t cl_seed_ = 0U; float cl_cover_ = -1.0F, cl_change_ = -1.0F;
    std::int32_t ground_tex_size_ = 0;
    bool shadow_dirty_ = true, cloud_dirty_ = true;
};

}  // namespace vw::loom_render
