#pragma once

#include <VWLoomRender/Scene/LoomBvhBuilder.hpp>
#include <VWLoomRender/Scene/LoomQuantizedBvh.hpp>
#include <VWLoomRender/Scene/LoomSceneTypes.hpp>
#include <VWScanCore/Model/Model.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

namespace vw::loom_render {

/// CPU-side scene geometry, TLAS, sun-ordered shadow TLAS, quantized 16B BVH, and terrain pool
/// consumed by `LoomWorldRenderer<Chip>`.
class LoomScenePool {
public:
    [[nodiscard]] BlasHandle add_model(const scan::Model& model, bool keep_origin = true) {
        if (model.levels.empty()) { return {}; }
        const auto& lvl = model.levels[0];
        std::vector<physics::Real3> pts;
        pts.reserve(lvl.points.size());
        for (const auto& p : lvl.points) { pts.push_back({p.x, p.y, p.z}); }
        const std::size_t tri_count = lvl.corners.size() / 3U;
        std::vector<std::uint32_t> tri_tag(tri_count, 0U);
        for (const auto& part : lvl.parts) {
            const std::size_t t0 = part.first_corner / 3U;
            const std::size_t t1 = std::min(tri_count, (part.first_corner + part.corner_count) / 3U);
            for (std::size_t t = t0; t < t1; ++t) {
                const std::uint32_t v0 = lvl.corners[t * 3U];
                const std::uint32_t vp = v0 < lvl.vertex_parts.size() ? lvl.vertex_parts[v0] : 0U;
                tri_tag[t] = (vp << 16U) | static_cast<std::uint32_t>(part.material & 0xFFFFU);
            }
        }
        return ingest_blas(pts, lvl.corners, tri_tag, keep_origin, [&](std::uint32_t tag) {
            const auto vp = static_cast<std::size_t>(tag >> 16U), mi = static_cast<std::size_t>(tag & 0xFFFFU);
            const std::string_view pname =
                (vp > 0U && vp <= model.parts.size()) ? std::string_view{model.parts[vp - 1U].name} : "";
            TriColor c = default_part_color(pname);
            if (pname.empty() && mi < model.materials.size()) {
                const auto& m = model.materials[mi];
                if (!(m.color[0] > 0.95F && m.color[1] > 0.95F && m.color[2] > 0.95F)) {
                    c = {m.color[0], m.color[1], m.color[2], std::clamp(1.0F - m.roughness, 0.10F, 0.95F)};
                }
            }
            return c;
        });
    }

    [[nodiscard]] BlasHandle add_mesh(std::span<const physics::Real3> points, std::span<const std::uint32_t> indices,
                                      std::span<const std::uint32_t> tri_parts, std::span<const std::string_view> part_names,
                                      bool keep_origin = false) {
        return ingest_blas(points, indices, tri_parts, keep_origin, [&](std::uint32_t vp) {
            return default_part_color((vp > 0U && vp <= part_names.size()) ? part_names[vp - 1U] : "");
        });
    }

    [[nodiscard]] BlasHandle add_primitive(things::Shape shape, TriColor color) {
        const auto global_tri_offset = static_cast<std::int32_t>(tris.size());
        auto blas = LoomBvhBuilder::build_primitive_blas(shape, global_tri_offset);
        if (blas.nodes.empty()) { return {}; }
        BlasHandle h{static_cast<std::int32_t>(blas_nodes.size()), static_cast<std::int32_t>(blas.nodes.size()),
                     global_tri_offset, static_cast<std::int32_t>(blas.tris.size()), blas.lo, blas.hi};
        blas_nodes.insert(blas_nodes.end(), blas.nodes.begin(), blas.nodes.end());
        tris.insert(tris.end(), blas.tris.begin(), blas.tris.end());
        colors.insert(colors.end(), blas.tris.size(), color);
        blas_dirty = true;
        return h;
    }

    void set_instances(std::span<const InstanceSpec> specs, const std::array<float, 3>& focus,
                       const std::array<float, 3>& sun_dir, float ground_y) {
        instances.clear();
        std::vector<std::array<float, 3>> wlo, whi;
        instances.reserve(specs.size()); wlo.reserve(specs.size()); whi.reserve(specs.size());
        for (const auto& s : specs) {
            if (!s.blas.valid()) { continue; }
            LoomInstance inst{}; std::array<float, 3> lo{}, hi{};
            LoomBvhBuilder::pack_instance(s, inst, lo, hi);
            instances.push_back(inst); wlo.push_back(lo); whi.push_back(hi);
        }
        LoomBvhBuilder::build_tlas(instances, wlo, whi, tlas_nodes, focus);
        primary_tlas_count = static_cast<std::int32_t>(tlas_nodes.size());
        LoomQuantizedBvh::build_instance_aabbs(instances, wlo, whi, inst_aabbs);

        std::vector<ThreadedNode> sh_tlas;
        LoomQuantizedBvh::build_shadow_tlas(instances, wlo, whi, sun_dir, ground_y, sh_tlas);
        shadow_tlas_offset = primary_tlas_count;
        shadow_tlas_count = static_cast<std::int32_t>(sh_tlas.size());
        tlas_nodes.insert(tlas_nodes.end(), sh_tlas.begin(), sh_tlas.end());

        std::vector<QuantizedNode> q_prim, q_sh;
        const bool ok_p = primary_tlas_count == 0 ||
            LoomQuantizedBvh::quantize(std::span<const ThreadedNode>{tlas_nodes.data(), static_cast<std::size_t>(primary_tlas_count)},
                                       q_prim, q_origin, q_scale);
        const bool ok_s = shadow_tlas_count == 0 ||
            LoomQuantizedBvh::quantize(sh_tlas, q_sh, q_sh_origin, q_sh_scale);
        qtlas_nodes.clear();
        quant_ready = ok_p && ok_s && !q_prim.empty();
        if (quant_ready) {
            qtlas_nodes.reserve(q_prim.size() + q_sh.size());
            qtlas_nodes.insert(qtlas_nodes.end(), q_prim.begin(), q_prim.end());
            qtlas_nodes.insert(qtlas_nodes.end(), q_sh.begin(), q_sh.end());
        }
        tlas_dirty = true;
    }

    void set_terrain_grid(std::span<const float> heights, std::int32_t side) {
        terrain_side = side;
        terrain.assign(heights.begin(), heights.end());
        const auto [lo, hi] = std::ranges::minmax_element(terrain);
        terrain_min_y = lo != terrain.end() ? *lo : -10.0F;
        terrain_max_y = hi != terrain.end() ? *hi : 10.0F;
        terrain_dirty = true;
    }

    std::vector<ThreadedNode> blas_nodes, tlas_nodes;
    std::vector<QuantizedNode> qtlas_nodes;
    std::vector<physics::MeshTriangle> tris;
    std::vector<TriColor> colors;
    std::vector<LoomInstance> instances;
    std::vector<InstanceAabb> inst_aabbs;
    std::vector<float> terrain;
    std::int32_t terrain_side = 0, primary_tlas_count = 0, shadow_tlas_offset = 0, shadow_tlas_count = 0;
    float terrain_min_y = -10.0F, terrain_max_y = 10.0F;
    std::array<float, 4> q_origin{}, q_scale{}, q_sh_origin{}, q_sh_scale{};
    bool blas_dirty = true, tlas_dirty = true, terrain_dirty = true, quant_ready = false;

private:
    [[nodiscard]] static TriColor default_part_color(std::string_view pname) {
        if (pname == "Windows") { return {0.03F, 0.06F, 0.11F, 0.95F}; }
        if (pname == "MainRotor" || pname == "TailRotor") { return {0.08F, 0.09F, 0.10F, 0.35F}; }
        if (pname == "CabinDoor") { return {0.32F, 0.38F, 0.46F, 0.48F}; }
        if (pname == "CyclicStick" || pname == "CollectiveLever") { return {0.75F, 0.18F, 0.10F, 0.50F}; }
        return {0.22F, 0.27F, 0.34F, 0.42F};
    }

    template <typename ColorFn>
    [[nodiscard]] BlasHandle ingest_blas(std::span<const physics::Real3> pts, std::span<const std::uint32_t> idx,
                                         std::span<const std::uint32_t> tags, bool keep_origin, ColorFn&& color_of) {
        const auto global_tri_offset = static_cast<std::int32_t>(tris.size());
        auto blas = LoomBvhBuilder::build_blas(pts, idx, tags, keep_origin, global_tri_offset);
        if (blas.nodes.empty()) { return {}; }
        BlasHandle h{static_cast<std::int32_t>(blas_nodes.size()), static_cast<std::int32_t>(blas.nodes.size()),
                     global_tri_offset, static_cast<std::int32_t>(blas.tris.size()), blas.lo, blas.hi};
        for (const auto& t : blas.tris) { colors.push_back(color_of(t.part_id)); }
        blas_nodes.insert(blas_nodes.end(), blas.nodes.begin(), blas.nodes.end());
        tris.insert(tris.end(), blas.tris.begin(), blas.tris.end());
        blas_dirty = true;
        return h;
    }
};

}  // namespace vw::loom_render
