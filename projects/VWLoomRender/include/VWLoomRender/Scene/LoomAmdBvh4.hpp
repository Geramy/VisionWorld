#pragma once

#include <VWLoomRender/Scene/LoomSceneTypes.hpp>
#include <VWPhysics/Shapes/MeshBvh.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <span>
#include <vector>

namespace vw::loom_render {

/// AMD RDNA 3 / 3.5 / 4 hardware BVH4 Box16 node (64 B = 1 cache line, node_ptr = (off >> 3) | 4).
struct alignas(16) AmdBox16Node {
    std::array<std::uint32_t, 4> children{0xFFFF'FFFFU, 0xFFFF'FFFFU, 0xFFFF'FFFFU, 0xFFFF'FFFFU};
    std::array<std::array<std::uint16_t, 6>, 4> coords{};
};
static_assert(sizeof(AmdBox16Node) == 64);

/// AMD RDNA 3 / 3.5 / 4 hardware BVH4 Box32 node (128 B, node_ptr = (off >> 3) | 5).
struct alignas(16) AmdBox32Node {
    std::array<std::uint32_t, 4> children{0xFFFF'FFFFU, 0xFFFF'FFFFU, 0xFFFF'FFFFU, 0xFFFF'FFFFU};
    std::array<std::array<float, 6>, 4> coords{};
    std::array<std::uint32_t, 4> reserved{};
};
static_assert(sizeof(AmdBox32Node) == 128);

/// AMD RDNA 3 / 3.5 / 4 hardware BVH4 Triangle node (64 B, node_ptr = (off >> 3) | 0).
struct alignas(16) AmdTriNode {
    std::array<float, 3> v0{}, v1{}, v2{};
    std::array<std::uint32_t, 3> pad0{};
    std::uint32_t triangle_id = 0, geom_flags = 0, pad1 = 0, id = 9U;
};
static_assert(sizeof(AmdTriNode) == 64);

/// Collapses binary SAH BVHs (`ThreadedNode`) into dense 4-wide AMD RDNA 3 / 3.5 / 4 hardware
/// BVH4 (`AmdBox16Node` / `AmdBox32Node` + `AmdTriNode`) consumed by `image_bvh_intersect_ray_nsa`.
class LoomAmdBvh4 {
public:
    static constexpr std::uint32_t kInvalidNode = 0xFFFF'FFFFU;
    static constexpr std::uint32_t kNodeTypeTri0 = 0U;
    static constexpr std::uint32_t kNodeTypeBox16 = 4U;
    static constexpr std::uint32_t kNodeTypeBox32 = 5U;
    static constexpr std::uint32_t kLeafInstFlag = 0x8000'0000U;

    [[nodiscard]] static std::int32_t float_as_i32(float f) { std::int32_t v = 0; std::memcpy(&v, &f, sizeof(v)); return v; }
    static void set_empty_box(std::array<float, 6>& dst) { dst = {1.0e30F, 1.0e30F, 1.0e30F, -1.0e30F, -1.0e30F, -1.0e30F}; }

    [[nodiscard]] static std::uint16_t float_to_f16(float v, bool round_up) {
        if (v == 0.0F) { return 0U; }
        std::uint32_t u = 0U; std::memcpy(&u, &v, sizeof(u));
        const std::uint32_t s = (u >> 31U) & 1U, m = u & 0x7F'FFFFU;
        const std::int32_t e = static_cast<std::int32_t>((u >> 23U) & 0xFFU) - 127;
        if (e < -14) { return round_up ? (s == 0U ? std::uint16_t{0x0400U} : std::uint16_t{0x8000U})
                                       : (s == 0U ? std::uint16_t{0x0000U} : std::uint16_t{0x8400U}); }
        auto h = static_cast<std::uint16_t>((s << 15U) | (static_cast<std::uint32_t>(e + 15) << 10U) | (m >> 13U));
        if ((m & 0x1FFFU) != 0U && ((round_up && s == 0U) || (!round_up && s == 1U))) { ++h; }
        return h;
    }

    [[nodiscard]] static float node_area(const ThreadedNode& n) {
        const float dx = std::max(0.0F, n.hi_leaf[0] - n.lo_miss[0]);
        const float dy = std::max(0.0F, n.hi_leaf[1] - n.lo_miss[1]);
        const float dz = std::max(0.0F, n.hi_leaf[2] - n.lo_miss[2]);
        return dx * dy + dy * dz + dz * dx;
    }

    static void merge_bb(std::array<float, 6>& dst, const std::array<float, 6>& src) {
        for (std::size_t a = 0U; a < 3U; ++a) { dst[a] = std::min(dst[a], src[a]); dst[a + 3U] = std::max(dst[a + 3U], src[a + 3U]); }
    }

    static void decode_binary_children(std::span<const ThreadedNode> nodes,
                                       std::vector<std::int32_t>& left, std::vector<std::int32_t>& right) {
        const std::size_t n = nodes.size();
        left.assign(n, -1); right.assign(n, -1);
        for (std::size_t i = 0U; i < n; ++i) {
            if (float_as_i32(nodes[i].hi_leaf[3]) != 0) { continue; }
            const std::int32_t l = static_cast<std::int32_t>(i + 1U);
            if (static_cast<std::size_t>(l) >= n) { continue; }
            left[i] = l;
            const std::int32_t r = float_as_i32(nodes[static_cast<std::size_t>(l)].lo_miss[3]);
            if (r >= 0 && static_cast<std::size_t>(r) < n) { right[i] = r; }
        }
    }

    static std::size_t greedy_expand_4(std::span<const ThreadedNode> nodes,
                                       const std::vector<std::int32_t>& left,
                                       const std::vector<std::int32_t>& right,
                                       std::int32_t root, std::array<std::int32_t, 4>& kids) {
        std::size_t kc = 0U;
        if (left[static_cast<std::size_t>(root)] >= 0) { kids[kc++] = left[static_cast<std::size_t>(root)]; }
        if (right[static_cast<std::size_t>(root)] >= 0) { kids[kc++] = right[static_cast<std::size_t>(root)]; }
        while (kc < 4U) {
            int best = -1; float best_a = -1.0F;
            for (std::size_t i = 0U; i < kc; ++i) {
                const auto cu = static_cast<std::size_t>(kids[i]);
                if (float_as_i32(nodes[cu].hi_leaf[3]) != 0 || left[cu] < 0 || right[cu] < 0) { continue; }
                const float a = node_area(nodes[cu]);
                if (a > best_a) { best_a = a; best = static_cast<int>(i); }
            }
            if (best < 0) { break; }
            const auto cu = static_cast<std::size_t>(kids[static_cast<std::size_t>(best)]);
            kids[static_cast<std::size_t>(best)] = left[cu];
            kids[kc++] = right[cu];
        }
        return kc;
    }

    static std::uint32_t emit_box(const std::array<std::uint32_t, 4>& ch,
                                  const std::array<std::array<float, 6>, 4>& co,
                                  bool force32, std::size_t fixed_off,
                                  std::vector<std::uint8_t>& out) {
        bool use32 = force32;
        for (std::size_t i = 0U; !use32 && i < 4U; ++i) {
            if (ch[i] == kInvalidNode) { continue; }
            for (float v : co[i]) { if (!std::isfinite(v) || std::fabs(v) > 65000.0F) { use32 = true; break; } }
        }
        const std::size_t sz = use32 ? sizeof(AmdBox32Node) : sizeof(AmdBox16Node);
        std::size_t off = fixed_off;
        if (off == ~std::size_t{0U}) {
            off = (out.size() + 63U) & ~std::size_t{63U};
            out.resize(off + sz, 0U);
        }
        if (!use32) {
            AmdBox16Node b{}; b.children = ch;
            for (std::size_t i = 0U; i < 4U; ++i) {
                if (ch[i] == kInvalidNode) { b.coords[i] = {0x7BFFU, 0x7BFFU, 0x7BFFU, 0xFBFFU, 0xFBFFU, 0xFBFFU}; continue; }
                for (std::size_t a = 0U; a < 3U; ++a) {
                    b.coords[i][a] = float_to_f16(co[i][a], false);
                    b.coords[i][a + 3U] = float_to_f16(co[i][a + 3U], true);
                }
            }
            std::memcpy(out.data() + off, &b, sizeof(b));
            return static_cast<std::uint32_t>(off >> 3U) | kNodeTypeBox16;
        }
        AmdBox32Node b{}; b.children = ch; b.coords = co;
        std::memcpy(out.data() + off, &b, sizeof(b));
        return static_cast<std::uint32_t>(off >> 3U) | kNodeTypeBox32;
    }

    /// Appends one dense BVH4 BLAS into `out_bytes`, returning its root `node_ptr`.
    [[nodiscard]] static std::uint32_t append_blas(std::span<const ThreadedNode> nodes,
                                                   std::span<const physics::MeshTriangle> tris,
                                                   std::vector<std::uint8_t>& out_bytes) {
        if (nodes.empty()) { return kInvalidNode; }
        std::vector<std::int32_t> left, right;
        decode_binary_children(nodes, left, right);
        auto emit_tri = [&](std::uint32_t gtri, std::array<float, 6>& bb) -> std::uint32_t {
            const auto& t = tris[gtri];
            const std::array<float, 3> v0{t.a.x, t.a.y, t.a.z};
            const std::array<float, 3> v1{t.a.x + t.e1.x, t.a.y + t.e1.y, t.a.z + t.e1.z};
            const std::array<float, 3> v2{t.a.x + t.e2.x, t.a.y + t.e2.y, t.a.z + t.e2.z};
            for (std::size_t a = 0U; a < 3U; ++a) {
                bb[a] = std::min({v0[a], v1[a], v2[a]}); bb[a + 3U] = std::max({v0[a], v1[a], v2[a]});
            }
            const std::size_t off = (out_bytes.size() + 63U) & ~std::size_t{63U};
            out_bytes.resize(off + sizeof(AmdTriNode), 0U);
            AmdTriNode tn{}; tn.v0 = v0; tn.v1 = v1; tn.v2 = v2; tn.triangle_id = gtri; tn.id = 9U;
            std::memcpy(out_bytes.data() + off, &tn, sizeof(tn));
            return static_cast<std::uint32_t>(off >> 3U) | kNodeTypeTri0;
        };
        auto emit_leaf = [&](auto& slf, std::uint32_t first, std::uint32_t cnt, std::array<float, 6>& bb) -> std::uint32_t {
            if (cnt == 1U) { return emit_tri(first, bb); }
            std::array<std::uint32_t, 4> ch{kInvalidNode, kInvalidNode, kInvalidNode, kInvalidNode};
            std::array<std::array<float, 6>, 4> co{};
            for (auto& c : co) { set_empty_box(c); }
            set_empty_box(bb);
            const std::uint32_t gcnt = std::min<std::uint32_t>(4U, cnt);
            for (std::uint32_t g = 0U; g < gcnt; ++g) {
                const std::uint32_t b = first + (g * cnt) / gcnt, e = first + ((g + 1U) * cnt) / gcnt;
                ch[g] = slf(slf, b, e - b, co[g]);
                merge_bb(bb, co[g]);
            }
            return emit_box(ch, co, false, ~std::size_t{0U}, out_bytes);
        };
        auto emit_node = [&](auto& self, std::int32_t idx, std::array<float, 6>& bb) -> std::uint32_t {
            const std::int32_t lpk = float_as_i32(nodes[static_cast<std::size_t>(idx)].hi_leaf[3]);
            if (lpk != 0) {
                return emit_leaf(emit_leaf, static_cast<std::uint32_t>(lpk) >> 8U,
                                 std::max(1U, static_cast<std::uint32_t>(lpk & 0xFF)), bb);
            }
            std::array<std::int32_t, 4> kids{-1, -1, -1, -1};
            const std::size_t kc = greedy_expand_4(nodes, left, right, idx, kids);
            struct Slot { bool tri = false; std::int32_t id = -1; };
            std::array<Slot, 4> slots{}; std::size_t sc = 0U, exp = 0U;
            for (std::size_t i = 0U; i < kc; ++i) {
                const std::int32_t pk = float_as_i32(nodes[static_cast<std::size_t>(kids[i])].hi_leaf[3]);
                exp += (pk != 0) ? std::max<std::size_t>(1U, static_cast<std::size_t>(pk & 0xFF)) : 1U;
            }
            for (std::size_t i = 0U; i < kc; ++i) {
                const std::int32_t pk = float_as_i32(nodes[static_cast<std::size_t>(kids[i])].hi_leaf[3]);
                if (exp <= 4U && pk != 0) {
                    const auto cnt = std::max(1U, static_cast<std::uint32_t>(pk & 0xFF));
                    const auto f = static_cast<std::uint32_t>(pk) >> 8U;
                    for (std::uint32_t t = 0U; t < cnt; ++t) { slots[sc++] = {true, static_cast<std::int32_t>(f + t)}; }
                } else { slots[sc++] = {false, kids[i]}; }
            }
            std::array<std::uint32_t, 4> ch{kInvalidNode, kInvalidNode, kInvalidNode, kInvalidNode};
            std::array<std::array<float, 6>, 4> co{};
            for (auto& c : co) { set_empty_box(c); }
            set_empty_box(bb);
            for (std::size_t i = 0U; i < sc; ++i) {
                ch[i] = slots[i].tri ? emit_tri(static_cast<std::uint32_t>(slots[i].id), co[i]) : self(self, slots[i].id, co[i]);
                merge_bb(bb, co[i]);
            }
            return emit_box(ch, co, false, ~std::size_t{0U}, out_bytes);
        };
        std::array<float, 6> root_bb{}; return emit_node(emit_node, 0, root_bb);
    }

    /// Builds a dense 4-wide AMD BVH4 TLAS (Box32 root at offset 0 -> ptr=5; Box16 interior nodes).
    [[nodiscard]] static std::uint32_t append_tlas(std::span<const ThreadedNode> nodes, std::vector<std::uint8_t>& out_bytes) {
        if (nodes.empty()) { return kInvalidNode; }
        std::vector<std::int32_t> left, right; decode_binary_children(nodes, left, right);
        auto emit_node = [&](auto& self, std::int32_t idx, bool root, std::array<float, 6>& bb) -> std::uint32_t {
            const auto& sn = nodes[static_cast<std::size_t>(idx)];
            bb = {sn.lo_miss[0], sn.lo_miss[1], sn.lo_miss[2], sn.hi_leaf[0], sn.hi_leaf[1], sn.hi_leaf[2]};
            const std::int32_t lpk = float_as_i32(sn.hi_leaf[3]);
            if (lpk != 0) { return kLeafInstFlag | (static_cast<std::uint32_t>(lpk) >> 8U); }
            std::array<std::int32_t, 4> kids{-1, -1, -1, -1};
            const std::size_t kc = greedy_expand_4(nodes, left, right, idx, kids);
            std::size_t roff = ~std::size_t{0U};
            if (root) { roff = (out_bytes.size() + 63U) & ~std::size_t{63U}; out_bytes.resize(roff + sizeof(AmdBox32Node), 0U); }
            std::array<std::uint32_t, 4> ch{kInvalidNode, kInvalidNode, kInvalidNode, kInvalidNode};
            std::array<std::array<float, 6>, 4> co{}; for (auto& c : co) { set_empty_box(c); }
            for (std::size_t i = 0U; i < kc; ++i) { ch[i] = self(self, kids[i], false, co[i]); }
            return emit_box(ch, co, root, roff, out_bytes);
        };
        std::array<float, 6> root_bb{};
        if (float_as_i32(nodes[0].hi_leaf[3]) != 0) {
            std::array<std::uint32_t, 4> ch{kLeafInstFlag | (static_cast<std::uint32_t>(float_as_i32(nodes[0].hi_leaf[3])) >> 8U), kInvalidNode, kInvalidNode, kInvalidNode};
            std::array<std::array<float, 6>, 4> co{}; for (auto& c : co) { set_empty_box(c); }
            co[0] = {nodes[0].lo_miss[0], nodes[0].lo_miss[1], nodes[0].lo_miss[2], nodes[0].hi_leaf[0], nodes[0].hi_leaf[1], nodes[0].hi_leaf[2]};
            return emit_box(ch, co, true, ~std::size_t{0U}, out_bytes);
        }
        return emit_node(emit_node, 0, true, root_bb);
    }
};

}  // namespace vw::loom_render
