#pragma once

#include <VWLoomRender/Backend/LoomWorldRenderer.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>

namespace vw::loom_render {

/// Per-pass GPU timing breakdown (in milliseconds) for `LoomWorldRenderer`.
struct PassTimings {
    double shadow_ms = 0.0;
    double prez_ms = 0.0;
    double find_edges_ms = 0.0;
    double edge_resolve_ms = 0.0;
    double edge2_ms = 0.0;
    double world_trace_ms = 0.0;
    double total_ms = 0.0;
    std::uint32_t edge_cells = 0U;
    std::uint32_t fast2_cells = 0U;
    std::uint32_t total_cells = 0U;
};

/// Measures individual GPU pass durations on any `LoomWorldRenderer<Chip>` backend.
class LoomPassProfiler {
public:
    template <typename Chip>
    [[nodiscard]] static const LoomScenePool& pool_of(const LoomWorldRenderer<Chip>& r) {
        return r.pool_;
    }

    template <typename Chip>
    [[nodiscard]] static bool profile(LoomWorldRenderer<Chip>& r, const RenderCamera& cam,
                                      int iters, PassTimings& out) {
        out = {};
        if (!r.prepare_frame(cam.width, cam.height, 1U, 0U)) { return false; }
        double warm_ms = 0.0;
        if (!r.render(cam, warm_ms)) { return false; }

        const auto run_one = [&](physics::KernelId k, auto&& args, physics::Workgroups wg) -> double {
            double sum = 0.0;
            for (int i = 0; i < iters; ++i) {
                r.chip_.launch_groups(k, args, wg, physics::Order::AfterAll);
                r.chip_.send();
                if (!r.chip_.finish()) { return -1.0; }
                sum += r.chip_.milliseconds();
            }
            return sum / static_cast<double>(iters);
        };

        const std::int32_t cell_w = (cam.width + 1) / 2, cell_h = (cam.height + 3) / 4;
        const std::int32_t pre_w = cell_w + 1, pre_h = cell_h + 1;
        const bool use_hw_rt = (cam.render_flags & kRenderFlagHardwareRt) != 0 && r.rt_.active();
        const bool is_hilly = r.pool_.terrain_side > 0 &&
                              (r.pool_.terrain_max_y - r.pool_.terrain_min_y) >= 0.05F &&
                              r.hilly_kernel_ != physics::KernelId::None;
        const auto ptx = static_cast<std::uint32_t>((pre_w + 7) / 8);
        const auto pty = static_cast<std::uint32_t>((pre_h + 7) / 8);
        const auto ftx = static_cast<std::uint32_t>((cell_w + 7) / 8);
        const auto fty = static_cast<std::uint32_t>((cell_h + 7) / 8);
        const auto max_eg = static_cast<std::uint32_t>((cell_w * cell_h * 8 + 63) / 64);
        const auto tx = static_cast<std::uint32_t>((cam.width + 7) / 8);
        const auto ty = static_cast<std::uint32_t>((cam.height + 7) / 8);

        const auto& active_tlas = use_hw_rt ? r.rt_.tlas_mem() : r.tlas_mem_;
        const auto& active_blas = use_hw_rt ? r.rt_.blas_mem(r.blas_mem_) : r.blas_mem_;

        // Shadow pass (when dirty/moving)
        if (r.shadow_kernel_ != physics::KernelId::None) {
            const bool rt_sh = use_hw_rt && r.rt_.shadow_kernel() != physics::KernelId::None;
            const std::array<physics::ChipMemory, 6> sh_args{
                r.shadow_cam_mem_, rt_sh ? r.rt_.shadow_tlas_mem() : r.tlas_mem_, r.inst_mem_,
                rt_sh ? r.rt_.blas_mem(r.blas_mem_) : r.blas_mem_, r.tris_mem_, r.shadow_depth_mem_};
            out.shadow_ms = run_one(rt_sh ? r.rt_.shadow_kernel() : r.shadow_kernel_, sh_args,
                {static_cast<std::uint32_t>((kShadowMapSize / 16) * (kShadowMapSize / 8)),
                 physics::kGroupLanes});
        }

        const std::array<physics::ChipMemory, 9> p_args{
            r.cam_mem_[0], active_tlas, r.inst_mem_, active_blas, r.tris_mem_,
            r.terrain_mem_, r.pre_inst_mem_, r.edge_list_mem_, r.fast2_list_mem_};
        const auto pk = use_hw_rt
            ? r.rt_.prez_kernel(is_hilly)
            : ((is_hilly && r.prez_hilly_kernel_ != physics::KernelId::None) ? r.prez_hilly_kernel_ : r.prez_kernel_);
        out.prez_ms = run_one(pk, p_args, {ptx * pty, physics::kGroupLanes});

        const std::array<physics::ChipMemory, 5> f_args{
            r.cam_mem_[0], r.pre_inst_mem_, r.inst_aabb_mem_, r.edge_list_mem_, r.fast2_list_mem_};
        double pf_sum = 0.0;
        for (int i = 0; i < iters; ++i) {
            r.chip_.launch_groups(pk, p_args, {ptx * pty, physics::kGroupLanes}, physics::Order::AfterAll);
            r.chip_.launch_groups(r.find_edges_kernel_, f_args, {ftx * fty, physics::kGroupLanes}, physics::Order::AfterAll);
            r.chip_.send();
            if (!r.chip_.finish()) { return false; }
            pf_sum += r.chip_.milliseconds();
        }
        out.find_edges_ms = std::max(0.0, (pf_sum / static_cast<double>(iters)) - out.prez_ms);

        out.total_cells = static_cast<std::uint32_t>(cell_w * cell_h);
        if (r.edge_list_mem_.data) {
            std::memcpy(&out.edge_cells, r.edge_list_mem_.data, sizeof(std::uint32_t));
        }
        if (r.fast2_list_mem_.data) {
            std::memcpy(&out.fast2_cells, r.fast2_list_mem_.data, sizeof(std::uint32_t));
        }

        const auto eg = std::min<std::uint32_t>(1024U, max_eg);
        const std::array<physics::ChipMemory, 16> e_args{
            r.cam_mem_[0], active_tlas, r.inst_mem_, active_blas, r.tris_mem_, r.colors_mem_,
            r.terrain_mem_, r.pixels_mem_[0], r.inst_aabb_mem_, r.edge_list_mem_, r.qtlas_mem_,
            r.shadow_depth_mem_, r.cloud_map_mem_, r.ground_atlas_mem_, r.tri_uvs_mem_, r.model_atlas_mem_};
        const bool want_q = !use_hw_rt && (cam.render_flags & kRenderFlagCompactBvh) != 0 &&
                            r.pool_.quant_ready && r.edge_q_kernel_ != physics::KernelId::None;
        const auto e_wg = use_hw_rt ? std::min<std::uint32_t>(8192U, max_eg) : eg;
        out.edge_resolve_ms = run_one(
            use_hw_rt ? r.rt_.edge_kernel() : (want_q ? r.edge_q_kernel_ : r.edge_kernel_), e_args,
            {e_wg, physics::kGroupLanes});

        const std::array<physics::ChipMemory, 9> e2_args{
            r.cam_mem_[0], r.inst_mem_, r.colors_mem_, r.pixels_mem_[0], r.inst_aabb_mem_,
            r.fast2_list_mem_, r.shadow_depth_mem_, r.cloud_map_mem_, r.ground_atlas_mem_};
        out.edge2_ms = run_one(r.edge2_kernel_, e2_args,
                               {std::min<std::uint32_t>(1024U, max_eg), physics::kGroupLanes});

        const std::array<physics::ChipMemory, 10> trace_args{
            r.cam_mem_[0], r.inst_mem_, r.colors_mem_, r.terrain_mem_, r.pixels_mem_[0],
            r.inst_aabb_mem_, r.pre_inst_mem_, r.shadow_depth_mem_, r.cloud_map_mem_, r.ground_atlas_mem_};
        out.world_trace_ms = run_one(r.kernel_, trace_args, {tx * ty, physics::kGroupLanes});

        double full_sum = 0.0;
        for (int i = 0; i < iters; ++i) {
            double ms = 0.0;
            if (!r.render(cam, ms)) { return false; }
            full_sum += ms;
        }
        out.total_ms = full_sum / static_cast<double>(iters);
        return true;
    }
};

}  // namespace vw::loom_render
