#pragma once

#include <VWLoomRender/Scene/LoomBvhBuilder.hpp>
#include <VWLoomRender/Scene/LoomPrimitives.hpp>
#include <VWLoomRender/Scene/LoomSceneTypes.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <span>
#include <vector>

namespace vw::loom_render {

/// Builds auxiliary acceleration structures for the pure-Loom world tracer:
/// 1. `InstanceAabb` array (`32 B/inst`) for screen-space tile binning and aligned-box fast-path.
/// 2. Compact shadow-caster-only SAH TLAS (skips flat ground slabs, ordered along `+sun`).
/// 3. Industry-standard 16-byte conservatively quantized stackless BVH (`QuantizedNode`).
class LoomQuantizedBvh {
public:
    /// Packs world AABBs + flags for every leaf-ordered instance (`32 B/inst`).
    static void build_instance_aabbs(std::span<const LoomInstance> instances,
                                     std::span<const std::array<float, 3>> wlo,
                                     std::span<const std::array<float, 3>> whi,
                                     std::vector<InstanceAabb>& out) {
        out.resize(instances.size());
        for (std::size_t i = 0U; i < instances.size(); ++i) {
            out[i].lo_flags = {wlo[i][0], wlo[i][1], wlo[i][2],
                               LoomBvhBuilder::bit_as_float(static_cast<std::int32_t>(instances[i].flags))};
            out[i].hi_id = {whi[i][0], whi[i][1], whi[i][2],
                            LoomBvhBuilder::bit_as_float(static_cast<std::int32_t>(i))};
        }
    }

    /// Builds a shadow-caster-only stackless SAH TLAS referencing indices into `instances` (no duplicate
    /// instance buffer needed!). Excludes flat ground-level slabs that cannot cast upward shadows, and
    /// orders child splits along `+sun` so `any_hit` shadow rays hit the nearest occluder first.
    static void build_shadow_tlas(std::span<const LoomInstance> instances,
                                  std::span<const std::array<float, 3>> wlo,
                                  std::span<const std::array<float, 3>> whi,
                                  const std::array<float, 3>& sun_dir,
                                  float ground_y,
                                  std::vector<ThreadedNode>& out_tlas) {
        out_tlas.clear();
        std::vector<std::uint32_t> order;
        order.reserve(instances.size());
        for (std::size_t i = 0U; i < instances.size(); ++i) {
            const float h = whi[i][1] - wlo[i][1];
            const bool flat_ground_slab = (whi[i][1] <= ground_y + 0.35F) && (h <= 0.45F);
            if (!flat_ground_slab) { order.push_back(static_cast<std::uint32_t>(i)); }
        }
        if (order.empty()) { return; }

        struct Node { std::array<float, 3> lo, hi; std::int32_t l = -1, r = -1; std::uint32_t idx = 0, cnt = 0; };
        std::vector<Node> tree;
        tree.reserve(order.size() * 2U);

        auto area = [](const std::array<float, 3>& a, const std::array<float, 3>& b) {
            const float dx = std::max(0.0F, b[0] - a[0]), dy = std::max(0.0F, b[1] - a[1]), dz = std::max(0.0F, b[2] - a[2]);
            return dx * dy + dy * dz + dz * dx;
        };
        auto grow = [](std::array<float, 3>& alo, std::array<float, 3>& ahi,
                       const std::array<float, 3>& xlo, const std::array<float, 3>& xhi) {
            for (std::size_t d = 0U; d < 3U; ++d) { alo[d] = std::min(alo[d], xlo[d]); ahi[d] = std::max(ahi[d], xhi[d]); }
        };

        auto split = [&](auto& self, std::size_t b, std::size_t e) -> std::int32_t {
            const auto me = static_cast<std::int32_t>(tree.size());
            tree.push_back({});
            std::array<float, 3> lo{1.0e30F, 1.0e30F, 1.0e30F}, hi{-1.0e30F, -1.0e30F, -1.0e30F};
            for (std::size_t i = b; i < e; ++i) { grow(lo, hi, wlo[order[i]], whi[order[i]]); }
            if (e - b <= 1U) {
                tree[static_cast<std::size_t>(me)] = {lo, hi, -1, -1, order[b], 1U};
                return me;
            }
            constexpr std::size_t kBins = 8U;
            constexpr std::array<float, 3> kInf{1.0e30F, 1.0e30F, 1.0e30F}, kNInf{-1.0e30F, -1.0e30F, -1.0e30F};
            std::size_t best_ax = 0U;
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
                        best_cost = cost; best_ax = ax;
                        best_split = cmin + (cmax - cmin) * static_cast<float>(k + 1U) / static_cast<float>(kBins);
                    }
                }
            }
            auto it = std::partition(order.begin() + static_cast<std::ptrdiff_t>(b),
                                     order.begin() + static_cast<std::ptrdiff_t>(e),
                                     [&](std::uint32_t id) { return 0.5F * (wlo[id][best_ax] + whi[id][best_ax]) < best_split; });
            std::size_t mid = static_cast<std::size_t>(it - order.begin());
            if (mid == b || mid == e) { mid = (b + e) / 2U; }
            const std::int32_t l = self(self, b, mid), r = self(self, mid, e);
            tree[static_cast<std::size_t>(me)] = {lo, hi, l, r, 0U, 0U};
            return me;
        };
        const std::int32_t root = split(split, 0U, order.size());

        auto sun_key = [&](std::int32_t id) {
            const auto& bn = tree[static_cast<std::size_t>(id)];
            return 0.5F * ((bn.lo[0] + bn.hi[0]) * sun_dir[0] + (bn.lo[1] + bn.hi[1]) * sun_dir[1] +
                           (bn.lo[2] + bn.hi[2]) * sun_dir[2]);
        };
        auto tsize = [&](auto& self, std::int32_t id) -> std::int32_t {
            const auto& n = tree[static_cast<std::size_t>(id)];
            return n.cnt > 0U ? 1 : (1 + self(self, n.l) + self(self, n.r));
        };
        out_tlas.reserve(tree.size());
        auto emit = [&](auto& self, std::int32_t id, std::int32_t miss_next) -> void {
            const auto my = static_cast<std::int32_t>(out_tlas.size());
            out_tlas.push_back({});
            const auto& n = tree[static_cast<std::size_t>(id)];
            std::int32_t packed = 0;
            if (n.cnt > 0U) {
                const bool abox = (instances[n.idx].flags & LoomPrimitives::kFlagAlignedBox) != 0U;
                packed = static_cast<std::int32_t>((n.idx << 8U) | 1U | (abox ? 128U : 0U));
            } else {
                // Visit sun-closest child first so closest-hit sun depth rays clamp immediately.
                const std::int32_t c0 = sun_key(n.l) >= sun_key(n.r) ? n.l : n.r;
                const std::int32_t c1 = c0 == n.l ? n.r : n.l;
                self(self, c0, my + 1 + tsize(tsize, c0));
                self(self, c1, miss_next);
            }
            out_tlas[static_cast<std::size_t>(my)].lo_miss = {n.lo[0], n.lo[1], n.lo[2], LoomBvhBuilder::bit_as_float(miss_next)};
            out_tlas[static_cast<std::size_t>(my)].hi_leaf = {n.hi[0], n.hi[1], n.hi[2], LoomBvhBuilder::bit_as_float(packed)};
        };
        emit(emit, root, -1);
    }

    /// Conservatively quantizes a 32-byte `ThreadedNode` stackless TLAS into 16-byte `QuantizedNode`s.
    /// Returns false if node count >= 65535 or any leaf references inst_idx >= 16384 or count > 1.
    [[nodiscard]] static bool quantize(std::span<const ThreadedNode> src,
                                       std::vector<QuantizedNode>& dst,
                                       std::array<float, 4>& origin,
                                       std::array<float, 4>& scale) {
        dst.clear();
        if (src.empty() || src.size() >= 65535U) { return false; }
        const std::array<float, 3> rlo{src[0].lo_miss[0], src[0].lo_miss[1], src[0].lo_miss[2]};
        const std::array<float, 3> rhi{src[0].hi_leaf[0], src[0].hi_leaf[1], src[0].hi_leaf[2]};
        std::array<float, 3> inv{};
        origin = {rlo[0], rlo[1], rlo[2], 0.0F};
        for (std::size_t a = 0U; a < 3U; ++a) {
            const float span = std::max(1.0e-3F, rhi[a] - rlo[a]);
            scale[a] = span / 65535.0F;
            inv[a] = 65535.0F / span;
        }
        scale[3] = 0.0F;
        auto q_lo = [&](float v, std::size_t a) -> std::uint32_t {
            const float t = std::clamp(std::floor((v - rlo[a]) * inv[a]), 0.0F, 65535.0F);
            return static_cast<std::uint32_t>(t);
        };
        auto q_hi = [&](float v, std::size_t a) -> std::uint32_t {
            const float t = std::clamp(std::ceil((v - rlo[a]) * inv[a]), 0.0F, 65535.0F);
            return static_cast<std::uint32_t>(t);
        };
        dst.resize(src.size());
        for (std::size_t i = 0U; i < src.size(); ++i) {
            std::int32_t miss = -1, leaf = 0;
            std::memcpy(&miss, &src[i].lo_miss[3], sizeof(miss));
            std::memcpy(&leaf, &src[i].hi_leaf[3], sizeof(leaf));
            const std::uint32_t miss_u16 = (miss < 0) ? 65535U : static_cast<std::uint32_t>(miss);
            std::uint32_t leaf_bits = 0U;
            if (leaf != 0) {
                const auto cnt = static_cast<std::uint32_t>(leaf & 127);
                const auto inst = static_cast<std::uint32_t>(leaf) >> 8U;
                const bool abox = (leaf & 128) != 0;
                if (cnt != 1U || inst >= 16384U) { dst.clear(); return false; }
                leaf_bits = (1U << 15U) | (abox ? (1U << 14U) : 0U) | inst;
            }
            const auto lx = q_lo(src[i].lo_miss[0], 0U), ly = q_lo(src[i].lo_miss[1], 1U), lz = q_lo(src[i].lo_miss[2], 2U);
            const auto hx = q_hi(src[i].hi_leaf[0], 0U), hy = q_hi(src[i].hi_leaf[1], 1U), hz = q_hi(src[i].hi_leaf[2], 2U);
            dst[i] = {lx | (ly << 16U), lz | (hx << 16U), hy | (hz << 16U), (miss_u16 << 16U) | leaf_bits};
        }
        return true;
    }
};

}  // namespace vw::loom_render
