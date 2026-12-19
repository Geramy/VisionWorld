#pragma once

#include <VWLoomRender/Scene/LoomBvhBuilder.hpp>
#include <VWLoomRender/Scene/LoomQuantizedBvh.hpp>
#include <VWLoomRender/Scene/LoomSceneTypes.hpp>
#include <VWLoomRender/Scene/LoomSmoothNormals.hpp>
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
    [[nodiscard]] std::int32_t add_model_texture(std::span<const std::uint32_t> rgba8) {
        const auto off = static_cast<std::int32_t>(model_atlas.size());
        model_atlas.insert(model_atlas.end(), rgba8.begin(), rgba8.end());
        blas_dirty = true; return off;
    }

    [[nodiscard]] BlasHandle add_model(const scan::Model& model, bool keep_origin = true,
                                       std::span<const std::pair<std::int32_t, std::int32_t>> pic_slices = {}) {
        if (model.levels.empty()) { return {}; }
        const auto& lvl = model.levels[0];
        std::vector<physics::Real3> pts;
        pts.reserve(lvl.points.size());
        for (const auto& p : lvl.points) { pts.push_back({p.x, p.y, p.z}); }
        const std::size_t tri_count = lvl.corners.size() / 3U;
        std::vector<std::uint32_t> tri_mat(tri_count, 0U), tri_vp(tri_count, 0U), tri_ids(tri_count, 0U);
        for (std::size_t t = 0; t < tri_count; ++t) { tri_ids[t] = static_cast<std::uint32_t>(t); }
        for (const auto& part : lvl.parts) {
            const std::size_t t0 = part.first_corner / 3U;
            const std::size_t t1 = std::min(tri_count, (part.first_corner + part.corner_count) / 3U);
            for (std::size_t t = t0; t < t1; ++t) {
                const std::uint32_t v0 = lvl.corners[t * 3U];
                tri_vp[t] = v0 < lvl.vertex_parts.size() ? lvl.vertex_parts[v0] : 0U;
                tri_mat[t] = static_cast<std::uint32_t>(part.material);
            }
        }
        return ingest_blas(pts, lvl.corners, tri_ids, keep_origin,
            [&](std::uint32_t ti) -> TriColor {
                const auto vp = static_cast<std::size_t>(tri_vp[ti]), mi = static_cast<std::size_t>(tri_mat[ti]);
                const std::string_view pname = (vp > 0U && vp <= model.parts.size()) ? std::string_view{model.parts[vp - 1U].name} : "";
                if (mi < model.materials.size()) {
                    const auto& m = model.materials[mi];
                    const bool has_tex = m.color_picture && *m.color_picture < pic_slices.size() && pic_slices[*m.color_picture].second > 0;
                    if (has_tex || pname.empty() || !(m.color[0] > 0.95F && m.color[1] > 0.95F && m.color[2] > 0.95F)) {
                        const auto pm = static_cast<std::uint32_t>(std::clamp(0.04F + 0.66F * m.metal, 0.0F, 1.0F) * 255.0F + 0.5F);
                        const auto pr = static_cast<std::uint32_t>(std::clamp(m.roughness, 0.0F, 1.0F) * 255.0F + 0.5F);
                        return {m.color[0], m.color[1], m.color[2], static_cast<float>((pm << 8U) | pr)};
                    }
                }
                return default_part_color(pname);
            },
            [&](std::uint32_t ti) -> TriUv {
                const auto mi = static_cast<std::size_t>(tri_mat[ti]);
                if (lvl.picture_places.size() != lvl.points.size() || mi >= model.materials.size() || !model.materials[mi].color_picture) { return {}; }
                const auto pi = static_cast<std::size_t>(*model.materials[mi].color_picture);
                if (pi >= pic_slices.size() || pic_slices[pi].second <= 0) { return {}; }
                const auto& u0 = lvl.picture_places[lvl.corners[ti * 3U]];
                const auto& u1 = lvl.picture_places[lvl.corners[ti * 3U + 1U]];
                const auto& u2 = lvl.picture_places[lvl.corners[ti * 3U + 2U]];
                return {u0[0], u0[1], u1[0] - u0[0], u1[1] - u0[1], u2[0] - u0[0], u2[1] - u0[1], pic_slices[pi].first, pic_slices[pi].second};
            });
    }

    [[nodiscard]] BlasHandle add_mesh(std::span<const physics::Real3> points, std::span<const std::uint32_t> indices,
                                      std::span<const std::uint32_t> tri_parts, std::span<const std::string_view> part_names,
                                      bool keep_origin = false, std::span<const std::array<float, 4>> tri_colors = {},
                                      std::span<const std::array<float, 2>> uvs = {},
                                      std::int32_t tex_offset = 0, std::int32_t tex_side = 0) {
        const std::size_t tc = indices.size() / 3U;
        std::vector<std::uint32_t> tri_ids(tc);
        for (std::size_t t = 0; t < tc; ++t) { tri_ids[t] = static_cast<std::uint32_t>(t); }
        return ingest_blas(points, indices, tri_ids, keep_origin,
            [&](std::uint32_t ti) -> TriColor {
                if (ti < tri_colors.size()) { const auto& c = tri_colors[ti]; return {c[0], c[1], c[2], c[3]}; }
                const std::uint32_t vp = ti < tri_parts.size() ? tri_parts[ti] : 0U;
                return default_part_color((vp > 0U && vp <= part_names.size()) ? part_names[vp - 1U] : "");
            },
            [&](std::uint32_t ti) -> TriUv {
                if (tex_side <= 0 || uvs.size() != points.size()) { return {}; }
                const auto& u0 = uvs[indices[ti * 3U]];
                const auto& u1 = uvs[indices[ti * 3U + 1U]];
                const auto& u2 = uvs[indices[ti * 3U + 2U]];
                return {u0[0], u0[1], u1[0] - u0[0], u1[1] - u0[1], u2[0] - u0[0], u2[1] - u0[1], tex_offset, tex_side};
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
        tri_uvs.insert(tri_uvs.end(), blas.tris.size(), TriUv{});
        blas_slices.push_back({h.tri_offset, h.tri_count}); blas_node_slices.push_back({h.node_offset, h.node_count});
        blas_dirty = true; return h;
    }

    void set_instances(std::span<const InstanceSpec> specs, const std::array<float, 3>& focus,
                       const std::array<float, 3>& sun_dir, float ground_y) {
        instances.clear();
        std::vector<std::array<float, 3>> wlo, whi;
        std::vector<const InstanceSpec*> valid_specs;
        instances.reserve(specs.size()); wlo.reserve(specs.size()); whi.reserve(specs.size()); valid_specs.reserve(specs.size());
        for (const auto& s : specs) {
            if (!s.blas.valid()) { continue; }
            LoomInstance inst{}; std::array<float, 3> lo{}, hi{};
            LoomBvhBuilder::pack_instance(s, inst, lo, hi);
            instances.push_back(inst); wlo.push_back(lo); whi.push_back(hi); valid_specs.push_back(&s);
        }
        std::vector<std::uint32_t> order;
        LoomBvhBuilder::build_tlas(instances, wlo, whi, tlas_nodes, focus, &order);
        primary_tlas_count = static_cast<std::int32_t>(tlas_nodes.size());
        LoomQuantizedBvh::build_instance_aabbs(instances, wlo, whi, inst_aabbs);
        rt_instances.clear(); rt_instances.reserve(instances.size());
        for (std::size_t i = 0U; i < instances.size(); ++i) {
            const auto& sp = *valid_specs[order[i]];
            std::uint32_t bi = 0U;
            for (std::size_t b = 0U; b < blas_slices.size(); ++b) {
                if (blas_slices[b].tri_offset == sp.blas.tri_offset) { bi = static_cast<std::uint32_t>(b); break; }
            }
            const bool flat_slab = (whi[i][1] <= ground_y + 0.35F) && ((whi[i][1] - wlo[i][1]) <= 0.45F);
            rt_instances.push_back(pack_rt_instance(sp, bi, flat_slab ? 1U : 3U));
        }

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

    /// Computes texel-snapped orthographic light-space projection rows (for `RenderCamera`) and
    /// raygen basis (for `LoomShadowDepth`), identical to Metal's `ShadowMapPass::light_matrix`.
    static void build_shadow_basis(const std::array<float, 3>& center, const std::array<float, 3>& sun,
                                   std::int32_t side, std::int32_t sh_off, std::int32_t sh_cnt,
                                   ShadowCamera& out_cam, std::array<float, 4>& sh_right,
                                   std::array<float, 4>& sh_up, std::array<float, 4>& sh_fwd) {
        const float sl = std::max(1.0e-6F, std::sqrt(sun[0] * sun[0] + sun[1] * sun[1] + sun[2] * sun[2]));
        const std::array<float, 3> fwd{-sun[0] / sl, -sun[1] / sl, -sun[2] / sl};
        const std::array<float, 3> uref = std::fabs(fwd[1]) > 0.98F ? std::array<float, 3>{0, 0, 1} : std::array<float, 3>{0, 1, 0};
        auto cross3 = [](const std::array<float, 3>& a, const std::array<float, 3>& b) { return std::array<float, 3>{a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; };
        auto dot3 = [](const std::array<float, 3>& a, const std::array<float, 3>& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
        auto r = cross3(uref, fwd);
        const float rl = std::max(1.0e-6F, std::sqrt(dot3(r, r)));
        r = {r[0] / rl, r[1] / rl, r[2] / rl}; const auto u = cross3(fwd, r);
        const float texel = (2.0F * kShadowHalfExtent) / static_cast<float>(side);
        const float cx = std::floor(dot3(r, center) / texel) * texel, cy = std::floor(dot3(u, center) / texel) * texel, cz = dot3(fwd, center);
        const float inv_e = 1.0F / kShadowHalfExtent, inv_d = 1.0F / (2.0F * kShadowHalfDepth), near_z = cz - kShadowHalfDepth;
        sh_right = {r[0] * inv_e, r[1] * inv_e, r[2] * inv_e, -cx * inv_e};
        sh_up = {u[0] * inv_e, u[1] * inv_e, u[2] * inv_e, -cy * inv_e};
        sh_fwd = {fwd[0] * inv_d, fwd[1] * inv_d, fwd[2] * inv_d, (kShadowHalfDepth - cz) * inv_d};
        out_cam = {side, sh_off, sh_cnt, 0,
                   {r[0] * cx + u[0] * cy + fwd[0] * near_z, r[1] * cx + u[1] * cy + fwd[1] * near_z, r[2] * cx + u[2] * cy + fwd[2] * near_z, 2.0F * kShadowHalfDepth},
                   {r[0] * kShadowHalfExtent, r[1] * kShadowHalfExtent, r[2] * kShadowHalfExtent, 0.0F},
                   {u[0] * kShadowHalfExtent, u[1] * kShadowHalfExtent, u[2] * kShadowHalfExtent, 0.0F},
                   {fwd[0], fwd[1], fwd[2], inv_d}, {}};
    }

    std::vector<ThreadedNode> blas_nodes, tlas_nodes;
    std::vector<QuantizedNode> qtlas_nodes;
    std::vector<physics::MeshTriangle> tris;
    std::vector<TriColor> colors;
    std::vector<TriUv> tri_uvs;
    std::vector<std::uint32_t> model_atlas;
    std::vector<LoomInstance> instances;
    std::vector<InstanceAabb> inst_aabbs;
    std::vector<physics::RtBlasSlice> blas_slices;
    std::vector<std::pair<std::int32_t, std::int32_t>> blas_node_slices;
    std::vector<physics::RtInstanceDesc> rt_instances;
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

    template <typename ColorFn, typename UvFn>
    [[nodiscard]] BlasHandle ingest_blas(std::span<const physics::Real3> pts, std::span<const std::uint32_t> idx,
                                         std::span<const std::uint32_t> tags, bool keep_origin,
                                         ColorFn&& color_of, UvFn&& uv_of) {
        const auto global_tri_offset = static_cast<std::int32_t>(tris.size());
        auto blas = LoomBvhBuilder::build_blas(pts, idx, tags, keep_origin, global_tri_offset);
        if (blas.nodes.empty()) { return {}; }
        const auto sn = LoomSmoothNormals::compute(pts, idx);
        BlasHandle h{static_cast<std::int32_t>(blas_nodes.size()), static_cast<std::int32_t>(blas.nodes.size()),
                     global_tri_offset, static_cast<std::int32_t>(blas.tris.size()), blas.lo, blas.hi};
        for (const auto& t : blas.tris) {
            colors.push_back(color_of(t.part_id));
            auto uv = uv_of(t.part_id);
            if (t.part_id < sn.size()) { uv.n0_oct = sn[t.part_id].n0; uv.n1_oct = sn[t.part_id].n1; uv.n2_oct = sn[t.part_id].n2; uv.smooth_flags = sn[t.part_id].flags; }
            tri_uvs.push_back(uv);
        }
        blas_nodes.insert(blas_nodes.end(), blas.nodes.begin(), blas.nodes.end());
        tris.insert(tris.end(), blas.tris.begin(), blas.tris.end());
        blas_slices.push_back({h.tri_offset, h.tri_count}); blas_node_slices.push_back({h.node_offset, h.node_count});
        blas_dirty = true; return h;
    }
};

}  // namespace vw::loom_render
