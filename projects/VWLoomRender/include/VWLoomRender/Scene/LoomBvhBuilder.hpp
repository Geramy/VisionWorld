#pragma once

#include <VWLoomRender/Scene/LoomPrimitives.hpp>
#include <VWLoomRender/Scene/LoomSceneTypes.hpp>
#include <VWPhysics/Shapes/MeshBvh.hpp>
#include <VWPhysics/Shapes/MeshBvhMaker.hpp>
#include <VWShared/Things/ThingForm.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <span>
#include <vector>

namespace vw::loom_render {

/// Builds stackless pre-order SAH BVHs (BLAS for meshes/primitives and TLAS for scene instances)
/// directly from `vw::physics::MeshBvhMaker` for zero-stack Loom GPU traversal.
class LoomBvhBuilder {
public:
    struct BlasData {
        std::vector<ThreadedNode> nodes;
        std::vector<physics::MeshTriangle> tris;
        std::array<float, 3> lo{};
        std::array<float, 3> hi{};
    };

    [[nodiscard]] static float bit_as_float(std::int32_t v) { float f = 0.0F; std::memcpy(&f, &v, sizeof(f)); return f; }

    /// Builds a stackless threaded BLAS from raw vertices + indices + optional per-triangle tags.
    /// When `keep_origin` is true, shifts vertices back out of MeshBvhMaker's centered origin.
    [[nodiscard]] static BlasData build_blas(std::span<const physics::Real3> points,
                                             std::span<const std::uint32_t> indices,
                                             std::span<const std::uint32_t> tri_tags,
                                             bool keep_origin,
                                             std::int32_t global_tri_offset = 0) {
        BlasData out;
        std::vector<physics::MeshNode> raw;
        physics::MeshHeader header{};
        if (physics::MeshBvhMaker::build(points, indices, raw, out.tris, header, tri_tags) !=
            physics::Refusal::None || raw.empty()) {
            return out;
        }
        if (keep_origin) {
            const float ox = header.middle.x, oy = header.middle.y, oz = header.middle.z;
            for (auto& n : raw) {
                n.min_x += ox; n.min_y += oy; n.min_z += oz;
                n.max_x += ox; n.max_y += oy; n.max_z += oz;
            }
            for (auto& t : out.tris) { t.a.x += ox; t.a.y += oy; t.a.z += oz; }
        }
        out.lo = {raw[0].min_x, raw[0].min_y, raw[0].min_z};
        out.hi = {raw[0].max_x, raw[0].max_y, raw[0].max_z};
        out.nodes.reserve(raw.size());
        auto emit = [&](auto& self, std::uint32_t idx, std::int32_t miss_next) -> void {
            const std::int32_t my = static_cast<std::int32_t>(out.nodes.size());
            out.nodes.push_back({});
            const auto& src = raw[idx];
            std::int32_t packed = 0;
            if (src.count > 0U) {
                const std::uint32_t gfirst = static_cast<std::uint32_t>(global_tri_offset) + src.first_or_left;
                packed = static_cast<std::int32_t>((gfirst << 8U) | std::min<std::uint32_t>(src.count, 255U));
            } else {
                const std::int32_t right_idx = my + 1 + static_cast<std::int32_t>(subtree_size(raw, src.first_or_left));
                self(self, src.first_or_left, right_idx);
                self(self, src.first_or_left + 1U, miss_next);
            }
            auto& dst = out.nodes[static_cast<std::size_t>(my)];
            dst.lo_miss = {src.min_x, src.min_y, src.min_z, bit_as_float(miss_next)};
            dst.hi_leaf = {src.max_x, src.max_y, src.max_z, bit_as_float(packed)};
        };
        emit(emit, 0U, -1);
        return out;
    }

    [[nodiscard]] static BlasData build_primitive_blas(things::Shape shape, std::int32_t global_tri_offset) {
        std::vector<physics::Real3> pts; std::vector<std::uint32_t> idx;
        LoomPrimitives::build(shape, pts, idx);
        return build_blas(pts, idx, {}, false, global_tri_offset);
    }

    /// Converts an `InstanceSpec` into a GPU `LoomInstance` and its world-space AABB.
    static void pack_instance(const InstanceSpec& spec, LoomInstance& out,
                              std::array<float, 3>& wlo, std::array<float, 3>& whi) {
        const float qx = spec.rotation[0], qy = spec.rotation[1], qz = spec.rotation[2], qw = spec.rotation[3];
        const float r00 = 1.0F - 2.0F * (qy * qy + qz * qz), r01 = 2.0F * (qx * qy - qw * qz), r02 = 2.0F * (qx * qz + qw * qy);
        const float r10 = 2.0F * (qx * qy + qw * qz), r11 = 1.0F - 2.0F * (qx * qx + qz * qz), r12 = 2.0F * (qy * qz - qw * qx);
        const float r20 = 2.0F * (qx * qz - qw * qy), r21 = 2.0F * (qy * qz + qw * qx), r22 = 1.0F - 2.0F * (qx * qx + qy * qy);
        const float sx = std::max(1.0e-4F, spec.scale[0]), sy = std::max(1.0e-4F, spec.scale[1]), sz = std::max(1.0e-4F, spec.scale[2]);
        const float isx = 1.0F / sx, isy = 1.0F / sy, isz = 1.0F / sz;
        const float px = spec.position[0], py = spec.position[1], pz = spec.position[2];

        // World -> Local: diag(inv_s) * R^T * (p - pos)
        out.inv_row0 = {r00 * isx, r10 * isx, r20 * isx, -(r00 * px + r10 * py + r20 * pz) * isx};
        out.inv_row1 = {r01 * isy, r11 * isy, r21 * isy, -(r01 * px + r11 * py + r21 * pz) * isy};
        out.inv_row2 = {r02 * isz, r12 * isz, r22 * isz, -(r02 * px + r12 * py + r22 * pz) * isz};
        // Local -> World normal transform: R * diag(inv_s)
        out.rot_row0 = {r00 * isx, r01 * isy, r02 * isz, 0.0F};
        out.rot_row1 = {r10 * isx, r11 * isy, r12 * isz, 0.0F};
        out.rot_row2 = {r20 * isx, r21 * isy, r22 * isz, 0.0F};
        out.blas_node_offset = spec.blas.node_offset; out.blas_node_count = spec.blas.node_count; out.reserved = spec.blas.tri_offset;
        const bool is_aligned_box = (spec.shape_flags & LoomPrimitives::kFlagAnalyticBox) != 0U &&
            (std::fabs(r00) + std::fabs(r01) + std::fabs(r02)) <= 1.0005F &&
            (std::fabs(r10) + std::fabs(r11) + std::fabs(r12)) <= 1.0005F &&
            (std::fabs(r20) + std::fabs(r21) + std::fabs(r22)) <= 1.0005F;
        out.flags = (spec.use_override_color ? LoomPrimitives::kFlagOverrideColor : 0U) | spec.shape_flags |
                    (is_aligned_box ? LoomPrimitives::kFlagAlignedBox : 0U);
        out.override_color = {spec.override_color.r, spec.override_color.g, spec.override_color.b, spec.override_color.gloss};
        wlo = {1.0e30F, 1.0e30F, 1.0e30F}; whi = {-1.0e30F, -1.0e30F, -1.0e30F};
        for (int c = 0; c < 8; ++c) {
            const float lx = ((c & 1) ? spec.blas.hi[0] : spec.blas.lo[0]) * sx;
            const float ly = ((c & 2) ? spec.blas.hi[1] : spec.blas.lo[1]) * sy;
            const float lz = ((c & 4) ? spec.blas.hi[2] : spec.blas.lo[2]) * sz;
            const float wx = px + r00 * lx + r01 * ly + r02 * lz, wy = py + r10 * lx + r11 * ly + r12 * lz, wz = pz + r20 * lx + r21 * ly + r22 * lz;
            wlo[0] = std::min(wlo[0], wx); wlo[1] = std::min(wlo[1], wy); wlo[2] = std::min(wlo[2], wz);
            whi[0] = std::max(whi[0], wx); whi[1] = std::max(whi[1], wy); whi[2] = std::max(whi[2], wz);
        }
    }

    /// Builds a stackless pre-order SAH TLAS ordered front-to-back around `focus` (`left = closer child`).
    static void build_tlas(std::vector<LoomInstance>& instances, std::vector<std::array<float, 3>>& wlo,
                           std::vector<std::array<float, 3>>& whi, std::vector<ThreadedNode>& out_tlas,
                           const std::array<float, 3>& focus = {0.0F, 0.0F, 0.0F},
                           std::vector<std::uint32_t>* out_order = nullptr) {
        out_tlas.clear(); if (out_order) { out_order->clear(); } if (instances.empty()) { return; }
        std::vector<std::uint32_t> order(instances.size());
        for (std::size_t i = 0; i < order.size(); ++i) { order[i] = static_cast<std::uint32_t>(i); }
        std::vector<LoomInstance> sorted; sorted.reserve(instances.size());
        std::vector<std::uint32_t> sorted_ids; sorted_ids.reserve(instances.size());
        std::vector<std::array<float, 3>> slo, shi; slo.reserve(instances.size()); shi.reserve(instances.size());
        struct BuildNode { std::array<float, 3> lo, hi; std::int32_t left = -1, right = -1; std::uint32_t first = 0, count = 0; };
        std::vector<BuildNode> tree; tree.reserve(instances.size() * 2U);
        auto split = [&](auto& self, std::size_t b, std::size_t e) -> std::int32_t {
            const std::int32_t me = static_cast<std::int32_t>(tree.size()); tree.push_back({});
            std::array<float, 3> lo{1.0e30F, 1.0e30F, 1.0e30F}, hi{-1.0e30F, -1.0e30F, -1.0e30F};
            for (std::size_t i = b; i < e; ++i) {
                for (std::size_t a = 0U; a < 3U; ++a) { lo[a] = std::min(lo[a], wlo[order[i]][a]); hi[a] = std::max(hi[a], whi[order[i]][a]); }
            }
            if (e - b <= 1U) {
                const auto first = static_cast<std::uint32_t>(sorted.size());
                for (std::size_t i = b; i < e; ++i) {
                    sorted.push_back(instances[order[i]]); sorted_ids.push_back(order[i]);
                    slo.push_back(wlo[order[i]]); shi.push_back(whi[order[i]]);
                }
                tree[static_cast<std::size_t>(me)] = {lo, hi, -1, -1, first, static_cast<std::uint32_t>(e - b)};
                return me;
            }
            auto area = [](const std::array<float, 3>& a, const std::array<float, 3>& b2) {
                const float dx = std::max(0.0F, b2[0] - a[0]), dy = std::max(0.0F, b2[1] - a[1]), dz = std::max(0.0F, b2[2] - a[2]);
                return dx * dy + dy * dz + dz * dx;
            };
            auto grow = [](std::array<float, 3>& alo, std::array<float, 3>& ahi,
                           const std::array<float, 3>& xlo, const std::array<float, 3>& xhi) {
                for (std::size_t d = 0U; d < 3U; ++d) { alo[d] = std::min(alo[d], xlo[d]); ahi[d] = std::max(ahi[d], xhi[d]); }
            };
            constexpr std::size_t kBins = 8U;
            constexpr std::array<float, 3> kInf{1.0e30F, 1.0e30F, 1.0e30F}, kNInf{-1.0e30F, -1.0e30F, -1.0e30F};
            std::size_t best_axis = 0U;
            float best_split = 0.0F, best_cost = 1.0e30F;
            for (std::size_t ax = 0U; ax < 3U; ++ax) {
                float cmin = 1.0e30F, cmax = -1.0e30F;
                for (std::size_t i = b; i < e; ++i) {
                    const float c = 0.5F * (wlo[order[i]][ax] + whi[order[i]][ax]);
                    cmin = std::min(cmin, c); cmax = std::max(cmax, c);
                }
                if (cmax - cmin < 1.0e-4F) { continue; }
                std::array<std::array<float, 3>, kBins> blo, bhi; blo.fill(kInf); bhi.fill(kNInf);
                std::array<std::size_t, kBins> bcnt{};
                const float inv_span = static_cast<float>(kBins) / (cmax - cmin);
                for (std::size_t i = b; i < e; ++i) {
                    const float c = 0.5F * (wlo[order[i]][ax] + whi[order[i]][ax]);
                    const auto bi = std::min<std::size_t>(kBins - 1U, static_cast<std::size_t>((c - cmin) * inv_span));
                    ++bcnt[bi]; grow(blo[bi], bhi[bi], wlo[order[i]], whi[order[i]]);
                }
                std::array<float, kBins> lcost{}, rcost{};
                auto alo = kInf, ahi = kNInf; std::size_t cnt = 0U;
                for (std::size_t k = 0U; k + 1U < kBins; ++k) {
                    if (bcnt[k] > 0U) { cnt += bcnt[k]; grow(alo, ahi, blo[k], bhi[k]); }
                    lcost[k] = static_cast<float>(cnt) * area(alo, ahi);
                }
                alo = kInf; ahi = kNInf; cnt = 0U;
                for (std::size_t k = kBins - 1U; k > 0U; --k) {
                    if (bcnt[k] > 0U) { cnt += bcnt[k]; grow(alo, ahi, blo[k], bhi[k]); }
                    rcost[k - 1U] = static_cast<float>(cnt) * area(alo, ahi);
                }
                for (std::size_t k = 0U; k + 1U < kBins; ++k) {
                    if (const float cost = lcost[k] + rcost[k]; cost < best_cost) {
                        best_cost = cost; best_axis = ax;
                        best_split = cmin + (cmax - cmin) * static_cast<float>(k + 1U) / static_cast<float>(kBins);
                    }
                }
            }
            auto mid_it = std::partition(
                order.begin() + static_cast<std::ptrdiff_t>(b), order.begin() + static_cast<std::ptrdiff_t>(e),
                [&](std::uint32_t idx) { return 0.5F * (wlo[idx][best_axis] + whi[idx][best_axis]) < best_split; });
            std::size_t mid = static_cast<std::size_t>(mid_it - order.begin());
            if (mid == b || mid == e) { mid = (b + e) / 2U; }
            const std::int32_t l = self(self, b, mid);
            const std::int32_t r = self(self, mid, e);
            tree[static_cast<std::size_t>(me)] = {lo, hi, l, r, 0U, 0U};
            return me;
        };
        const std::int32_t root = split(split, 0U, order.size());
        instances = std::move(sorted); wlo = std::move(slo); whi = std::move(shi);
        if (out_order) { *out_order = std::move(sorted_ids); }

        auto box_key = [&](std::int32_t id) {
            const auto& bn = tree[static_cast<std::size_t>(id)];
            float d2 = 0.0F, c2 = 0.0F;
            for (std::size_t a = 0U; a < 3U; ++a) {
                const float v = std::clamp(focus[a], bn.lo[a], bn.hi[a]) - focus[a], c = 0.5F * (bn.lo[a] + bn.hi[a]) - focus[a];
                d2 += v * v; c2 += c * c;
            }
            return d2 > 0.0F ? d2 : (c2 * 1.0e-6F);
        };
        auto tsize = [&](auto& self, std::int32_t id) -> std::int32_t {
            const auto& n = tree[static_cast<std::size_t>(id)];
            return n.count > 0U ? 1 : (1 + self(self, n.left) + self(self, n.right));
        };
        out_tlas.reserve(tree.size());
        auto emit = [&](auto& self, std::int32_t id, std::int32_t miss_next) -> void {
            const auto my = static_cast<std::int32_t>(out_tlas.size()); out_tlas.push_back({});
            const auto& n = tree[static_cast<std::size_t>(id)];
            std::int32_t packed = 0;
            if (n.count > 0U) {
                const bool abox = n.count == 1U && (instances[n.first].flags & LoomPrimitives::kFlagAlignedBox) != 0U;
                packed = static_cast<std::int32_t>((n.first << 8U) | std::min<std::uint32_t>(n.count, 127U) | (abox ? 128U : 0U));
            }
            else {
                const std::int32_t c0 = box_key(n.left) <= box_key(n.right) ? n.left : n.right, c1 = c0 == n.left ? n.right : n.left;
                self(self, c0, my + 1 + tsize(tsize, c0)); self(self, c1, miss_next);
            }
            out_tlas[static_cast<std::size_t>(my)].lo_miss = {n.lo[0], n.lo[1], n.lo[2], bit_as_float(miss_next)};
            out_tlas[static_cast<std::size_t>(my)].hi_leaf = {n.hi[0], n.hi[1], n.hi[2], bit_as_float(packed)};
        };
        emit(emit, root, -1);
    }

private:
    [[nodiscard]] static std::size_t subtree_size(const std::vector<physics::MeshNode>& nodes, std::uint32_t idx) {
        return nodes[idx].count > 0U ? 1U : (1U + subtree_size(nodes, nodes[idx].first_or_left) + subtree_size(nodes, nodes[idx].first_or_left + 1U));
    }
};

}  // namespace vw::loom_render
