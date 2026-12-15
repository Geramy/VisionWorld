#include <hip/hip_runtime.h>
#include <cmath>
#include <cstdint>

namespace {

struct Real3 { float x, y, z; };
struct Turn { float x, y, z, w; };
struct Shape { Real3 half; float radius; std::uint32_t sort; float reach; std::uint32_t hull; float cubic_metres; };
struct TouchPoint { Real3 arm; float gap; float pressed; std::uint32_t mark; float strongest; float apart; };
struct Manifold {
    Real3 normal; std::uint32_t count; Real3 offset; float friction;
    Real3 dragged; float twisted; float bounce; float rolling; float unused[2];
    TouchPoint points[4];
};
struct alignas(16) MeshNode { float4 lo_left; float4 hi_count; };
struct alignas(16) MeshTriangle { float4 a; float4 e1; float4 e2; float4 normal; };
struct alignas(16) MeshHeader {
    std::uint32_t node_offset, node_count, tri_offset, tri_count;
    Real3 half; float reach; Real3 middle; float cubic_metres; std::uint32_t vertex_count; std::uint32_t pad[3];
};
struct alignas(16) MeshPairWork {
    Shape mesh_shape; Turn mesh_turn; Shape other_shape; Turn other_turn;
    Real3 offset; float margin; std::uint32_t flipped; std::uint32_t pad[3];
};
struct alignas(16) MeshRayWork { Shape mesh_shape; Turn mesh_turn; Real3 from; float pad0; Real3 way; float pad1; };
struct alignas(16) MeshRayOut { float part; Real3 normal; std::uint32_t hit; std::uint32_t pad[3]; };
struct alignas(16) MeshDispatchInfo { std::uint32_t count, header_count, hull_count, pad; };

__device__ __forceinline__ Real3 f4_r3(float4 v) { return {v.x, v.y, v.z}; }
__device__ __forceinline__ Real3 r_add(Real3 a, Real3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
__device__ __forceinline__ Real3 r_sub(Real3 a, Real3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
__device__ __forceinline__ Real3 r_mul(Real3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
__device__ __forceinline__ Real3 r_sc(Real3 a, Real3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
__device__ __forceinline__ Real3 r_neg(Real3 a) { return {-a.x, -a.y, -a.z}; }
__device__ __forceinline__ float r_dot(Real3 a, Real3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
__device__ __forceinline__ Real3 r_cross(Real3 a, Real3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
__device__ __forceinline__ Real3 t_apply(Turn q, Real3 v) {
    Real3 u{q.x, q.y, q.z};
    Real3 t = r_mul(r_cross(u, v), 2.0f);
    return r_add(r_add(v, r_mul(t, q.w)), r_cross(u, t));
}
__device__ __forceinline__ Turn t_back(Turn q) { return {-q.x, -q.y, -q.z, q.w}; }
__device__ __forceinline__ Turn t_mul(Turn a, Turn b) {
    Turn r{a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
           a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
    float inv = rsqrtf(r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w);
    return {r.x * inv, r.y * inv, r.z * inv, r.w * inv};
}
__device__ __forceinline__ float clamp01(float x) { return x < 0.0f ? 0.0f : (x > 1.0f ? 1.0f : x); }

__device__ __forceinline__ Real3 closest_pt_tri(Real3 p, Real3 a, Real3 e1, Real3 e2) {
    Real3 ap = r_sub(p, a);
    float d1 = r_dot(e1, ap), d2 = r_dot(e2, ap);
    if (d1 <= 0.0f && d2 <= 0.0f) return a;
    Real3 b = r_add(a, e1), bp = r_sub(p, b);
    float d3 = r_dot(e1, bp), d4 = r_dot(e2, bp);
    if (d3 >= 0.0f && d4 <= d3) return b;
    float vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f) return r_add(a, r_mul(e1, d1 / (d1 - d3)));
    Real3 c = r_add(a, e2), cp = r_sub(p, c);
    float d5 = r_dot(e1, cp), d6 = r_dot(e2, cp);
    if (d6 >= 0.0f && d5 <= d6) return c;
    float vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f) return r_add(a, r_mul(e2, d2 / (d2 - d6)));
    float va = d3 * d6 - d5 * d4;
    if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f)
        return r_add(b, r_mul(r_sub(c, b), (d4 - d3) / ((d4 - d3) + (d5 - d6))));
    float denom = 1.0f / (va + vb + vc);
    return r_add(a, r_add(r_mul(e1, vb * denom), r_mul(e2, vc * denom)));
}

__device__ __forceinline__ void seg_edge(Real3 p0, Real3 seg, float seg2, Real3 q0, Real3 q1,
                                         float& best, Real3& os, Real3& ot) {
    Real3 e = r_sub(q1, q0), r = r_sub(p0, q0);
    float ed = r_dot(e, e), bd = r_dot(seg, e), cd = r_dot(seg, r), fd = r_dot(e, r);
    float det = seg2 * ed - bd * bd;
    float s = det > 1.0e-10f ? clamp01((bd * fd - cd * ed) / det) : 0.0f;
    float u = (bd * s + fd) / (ed > 1.0e-10f ? ed : 1.0f);
    if (u < 0.0f) { u = 0.0f; s = clamp01(-cd / seg2); }
    else if (u > 1.0f) { u = 1.0f; s = clamp01((bd - cd) / seg2); }
    Real3 sp = r_add(p0, r_mul(seg, s)), tp = r_add(q0, r_mul(e, u)), d = r_sub(sp, tp);
    float d2 = r_dot(d, d);
    if (d2 < best) { best = d2; os = sp; ot = tp; }
}

__device__ __forceinline__ void closest_seg_tri(Real3 p0, Real3 p1, Real3 a, Real3 e1, Real3 e2, Real3 n,
                                                Real3& os, Real3& ot) {
    Real3 seg = r_sub(p1, p0);
    float seg2 = r_dot(seg, seg);
    if (seg2 < 1.0e-10f) { os = p0; ot = closest_pt_tri(p0, a, e1, e2); return; }
    Real3 tp0 = closest_pt_tri(p0, a, e1, e2), d = r_sub(p0, tp0);
    float best = r_dot(d, d); os = p0; ot = tp0;
    Real3 tp1 = closest_pt_tri(p1, a, e1, e2); d = r_sub(p1, tp1);
    float d2 = r_dot(d, d); if (d2 < best) { best = d2; os = p1; ot = tp1; }
    float denom = r_dot(n, seg);
    if (fabsf(denom) > 1.0e-7f) {
        float t = r_dot(n, r_sub(a, p0)) / denom;
        if (t > 0.0f && t < 1.0f) {
            Real3 pm = r_add(p0, r_mul(seg, t)), tpm = closest_pt_tri(pm, a, e1, e2);
            d = r_sub(pm, tpm); d2 = r_dot(d, d);
            if (d2 < best) { best = d2; os = pm; ot = tpm; }
        }
    }
    Real3 b = r_add(a, e1), c = r_add(a, e2);
    seg_edge(p0, seg, seg2, a, b, best, os, ot);
    seg_edge(p0, seg, seg2, b, c, best, os, ot);
    seg_edge(p0, seg, seg2, c, a, best, os, ot);
}

__device__ __forceinline__ bool box_hits_node(MeshNode n, Real3 lo, Real3 hi) {
    return n.hi_count.x >= lo.x && n.lo_left.x <= hi.x && n.hi_count.y >= lo.y &&
           n.lo_left.y <= hi.y && n.hi_count.z >= lo.z && n.lo_left.z <= hi.z;
}

__device__ __forceinline__ float ray_box_near(MeshNode n, Real3 from, Real3 inv_w, float max_t) {
    float tx1 = (n.lo_left.x - from.x) * inv_w.x, tx2 = (n.hi_count.x - from.x) * inv_w.x;
    float tmin = fminf(tx1, tx2), tmax = fmaxf(tx1, tx2);
    float ty1 = (n.lo_left.y - from.y) * inv_w.y, ty2 = (n.hi_count.y - from.y) * inv_w.y;
    tmin = fmaxf(tmin, fminf(ty1, ty2)); tmax = fminf(tmax, fmaxf(ty1, ty2));
    float tz1 = (n.lo_left.z - from.z) * inv_w.z, tz2 = (n.hi_count.z - from.z) * inv_w.z;
    tmin = fmaxf(tmin, fminf(tz1, tz2)); tmax = fminf(tmax, fmaxf(tz1, tz2));
    if (tmax < 0.0f || tmin > tmax || tmin > max_t) return max_t + 1.0f;
    return fmaxf(tmin, 0.0f);
}

struct MiniManifold {
    Real3 normal; float deepest; std::uint32_t count;
    Real3 a0, a1, a2, a3; float g0, g1, g2, g3; std::uint32_t m0, m1, m2, m3;
};

__device__ __forceinline__ void mini_add(MiniManifold& m, Real3 arm, float gap, std::uint32_t mark, Real3 n) {
    if (gap < m.deepest) { m.deepest = gap; m.normal = n; }
    if (m.count > 0) { Real3 d = r_sub(m.a0, arm); if (r_dot(d, d) < 0.0004f) { if (gap < m.g0) { m.a0 = arm; m.g0 = gap; m.m0 = mark; } return; } }
    if (m.count > 1) { Real3 d = r_sub(m.a1, arm); if (r_dot(d, d) < 0.0004f) { if (gap < m.g1) { m.a1 = arm; m.g1 = gap; m.m1 = mark; } return; } }
    if (m.count > 2) { Real3 d = r_sub(m.a2, arm); if (r_dot(d, d) < 0.0004f) { if (gap < m.g2) { m.a2 = arm; m.g2 = gap; m.m2 = mark; } return; } }
    if (m.count > 3) { Real3 d = r_sub(m.a3, arm); if (r_dot(d, d) < 0.0004f) { if (gap < m.g3) { m.a3 = arm; m.g3 = gap; m.m3 = mark; } return; } }
    if (m.count < 4) {
        if (m.count == 0) { m.a0 = arm; m.g0 = gap; m.m0 = mark; }
        else if (m.count == 1) { m.a1 = arm; m.g1 = gap; m.m1 = mark; }
        else if (m.count == 2) { m.a2 = arm; m.g2 = gap; m.m2 = mark; }
        else { m.a3 = arm; m.g3 = gap; m.m3 = mark; }
        ++m.count; return;
    }
    std::uint32_t w = 0; float wg = m.g0;
    if (m.g1 > wg) { w = 1; wg = m.g1; }
    if (m.g2 > wg) { w = 2; wg = m.g2; }
    if (m.g3 > wg) { w = 3; wg = m.g3; }
    if (gap < wg) {
        if (w == 0) { m.a0 = arm; m.g0 = gap; m.m0 = mark; }
        else if (w == 1) { m.a1 = arm; m.g1 = gap; m.m1 = mark; }
        else if (w == 2) { m.a2 = arm; m.g2 = gap; m.m2 = mark; }
        else { m.a3 = arm; m.g3 = gap; m.m3 = mark; }
    }
}

}  // namespace

extern "C" __global__ __launch_bounds__(64) void MeshContacts(
    const MeshDispatchInfo* __restrict__ info, const MeshHeader* __restrict__ headers,
    const MeshNode* __restrict__ nodes, const MeshTriangle* __restrict__ tris,
    const void* __restrict__ /*hulls*/, const MeshPairWork* __restrict__ works,
    Manifold* __restrict__ outs) {
    __shared__ std::uint32_t stack[32][64];
    const std::uint32_t lid = __builtin_amdgcn_workitem_id_x();
    const std::uint32_t gid = __builtin_amdgcn_workgroup_id_x() * 64U + lid;
    if (gid >= info->count) return;
    MeshPairWork w = works[gid];
    if (w.mesh_shape.hull >= info->header_count) { outs[gid].count = 0; outs[gid].offset = w.offset; return; }
    MeshHeader h = headers[w.mesh_shape.hull];
    Real3 sc{h.half.x > 1.0e-6f ? w.mesh_shape.half.x / h.half.x : 1.0f,
             h.half.y > 1.0e-6f ? w.mesh_shape.half.y / h.half.y : 1.0f,
             h.half.z > 1.0e-6f ? w.mesh_shape.half.z / h.half.z : 1.0f};
    Real3 inv_s{sc.x > 1.0e-6f ? 1.0f / sc.x : 1.0f, sc.y > 1.0e-6f ? 1.0f / sc.y : 1.0f,
                sc.z > 1.0e-6f ? 1.0f / sc.z : 1.0f};
    Turn back = t_back(w.mesh_turn);
    Real3 off_local = t_apply(back, w.flipped ? r_neg(w.offset) : w.offset);
    std::uint32_t sort = w.other_shape.sort;
    bool is_round = (sort == 0 || sort == 2);
    Real3 p0 = off_local, p1 = off_local, bx{}, by{}, bz{};
    float reach = w.other_shape.radius + w.margin, reach2 = reach * reach;
    Real3 q_lo, q_hi;
    if (is_round) {
        Real3 ax = sort == 2 ? t_apply(back, t_apply(w.other_turn, {0.0f, w.other_shape.half.y, 0.0f})) : Real3{0, 0, 0};
        p0 = r_sub(off_local, ax); p1 = r_add(off_local, ax);
        q_lo = {fminf(p0.x, p1.x) - reach, fminf(p0.y, p1.y) - reach, fminf(p0.z, p1.z) - reach};
        q_hi = {fmaxf(p0.x, p1.x) + reach, fmaxf(p0.y, p1.y) + reach, fmaxf(p0.z, p1.z) + reach};
    } else {
        Turn rel = t_mul(back, w.other_turn);
        bx = t_apply(rel, {w.other_shape.half.x, 0.0f, 0.0f});
        by = t_apply(rel, {0.0f, w.other_shape.half.y, 0.0f});
        bz = t_apply(rel, {0.0f, 0.0f, w.other_shape.half.z});
        float pad = w.margin + 0.02f;
        Real3 ext{fabsf(bx.x) + fabsf(by.x) + fabsf(bz.x) + pad,
                  fabsf(bx.y) + fabsf(by.y) + fabsf(bz.y) + pad,
                  fabsf(bx.z) + fabsf(by.z) + fabsf(bz.z) + pad};
        q_lo = r_sub(off_local, ext); q_hi = r_add(off_local, ext);
    }
    Real3 lo = r_sc(q_lo, inv_s), hi = r_sc(q_hi, inv_s);
    MiniManifold mm{{}, 1.0e30f, 0, {}, {}, {}, {}, 0, 0, 0, 0, 0, 0, 0, 0};
    int top = 0;
    if (h.node_count > 0 && box_hits_node(nodes[h.node_offset], lo, hi)) stack[top++][lid] = h.node_offset;
    while (top > 0) {
        MeshNode nd = nodes[stack[--top][lid]];
        std::uint32_t cnt = __float_as_uint(nd.hi_count.w);
        std::uint32_t first = __float_as_uint(nd.lo_left.w);
        if (cnt > 0) {
            for (std::uint32_t i = 0; i < cnt; ++i) {
                std::uint32_t ti = first + i;
                MeshTriangle t = tris[ti];
                Real3 a = r_sc(f4_r3(t.a), sc), n = r_sc(f4_r3(t.normal), inv_s);
                float nl2 = r_dot(n, n); if (nl2 < 1.0e-14f) continue;
                n = r_mul(n, 1.0f / sqrtf(nl2));
                if (is_round) {
                    float d0 = r_dot(n, r_sub(p0, a));
                    if (sort == 0) {
                        if (fabsf(d0) > reach) continue;
                        Real3 tp = closest_pt_tri(p0, a, r_sc(f4_r3(t.e1), sc), r_sc(f4_r3(t.e2), sc));
                        Real3 d = r_sub(p0, tp); float d2 = r_dot(d, d);
                        if (d2 > reach2) continue;
                        float dist = sqrtf(d2);
                        Real3 dl = dist > 1.0e-6f ? r_mul(d, 1.0f / dist) : (d0 >= 0.0f ? n : r_neg(n));
                        float gap = dist - w.other_shape.radius;
                        if (gap <= w.margin) mini_add(mm, t_apply(w.mesh_turn, tp), gap, ti, t_apply(w.mesh_turn, dl));
                    } else {
                        float d1 = r_dot(n, r_sub(p1, a));
                        if ((d0 > reach && d1 > reach) || (d0 < -reach && d1 < -reach)) continue;
                        Real3 sp, tp; closest_seg_tri(p0, p1, a, r_sc(f4_r3(t.e1), sc), r_sc(f4_r3(t.e2), sc), n, sp, tp);
                        Real3 d = r_sub(sp, tp); float d2 = r_dot(d, d);
                        if (d2 > reach2) continue;
                        float dist = sqrtf(d2);
                        Real3 dl = dist > 1.0e-6f ? r_mul(d, 1.0f / dist) : (r_dot(n, r_sub(off_local, a)) >= 0.0f ? n : r_neg(n));
                        float gap = dist - w.other_shape.radius;
                        if (gap <= w.margin) mini_add(mm, t_apply(w.mesh_turn, tp), gap, ti, t_apply(w.mesh_turn, dl));
                    }
                } else {
                    float sdc = r_dot(n, r_sub(off_local, a));
                    if (sdc < 0.0f) { n = r_neg(n); sdc = -sdc; }
                    float rproj = fabsf(r_dot(n, bx)) + fabsf(r_dot(n, by)) + fabsf(r_dot(n, bz));
                    if (sdc - rproj > w.margin) continue;
                    Real3 e1 = r_sc(f4_r3(t.e1), sc), e2 = r_sc(f4_r3(t.e2), sc);
                    float lim = w.margin + 0.02f, lim2 = lim * lim, min_sd = -0.05f - w.other_shape.reach;
                    for (std::uint32_t pi = 0; pi < 8; ++pi) {
                        Real3 pr = r_add(off_local, r_add(r_add((pi & 4U) ? bx : r_neg(bx), (pi & 2U) ? by : r_neg(by)), (pi & 1U) ? bz : r_neg(bz)));
                        float sd = r_dot(n, r_sub(pr, a));
                        if (sd > w.margin || sd < min_sd) continue;
                        Real3 cp = closest_pt_tri(pr, a, e1, e2);
                        Real3 lat = r_sub(r_sub(pr, r_mul(n, sd)), cp);
                        if (r_dot(lat, lat) <= lim2)
                            mini_add(mm, t_apply(w.mesh_turn, cp), sd, (ti << 5U) | pi, t_apply(w.mesh_turn, n));
                    }
                }
            }
        } else if (top + 2 <= 32) {
            if (box_hits_node(nodes[first], lo, hi)) stack[top++][lid] = first;
            if (box_hits_node(nodes[first + 1], lo, hi)) stack[top++][lid] = first + 1;
        }
    }
    if (mm.count == 0) { outs[gid].count = 0; outs[gid].offset = w.offset; return; }
    Manifold out_m{};
    out_m.offset = w.offset; out_m.count = mm.count;
    Real3 off = w.flipped ? w.offset : Real3{0, 0, 0};
    out_m.normal = w.flipped ? r_neg(mm.normal) : mm.normal;
    if (mm.count > 0) out_m.points[0] = {r_add(mm.a0, off), mm.g0, 0.0f, mm.m0, 0.0f, 0.0f};
    if (mm.count > 1) out_m.points[1] = {r_add(mm.a1, off), mm.g1, 0.0f, mm.m1, 0.0f, 0.0f};
    if (mm.count > 2) out_m.points[2] = {r_add(mm.a2, off), mm.g2, 0.0f, mm.m2, 0.0f, 0.0f};
    if (mm.count > 3) out_m.points[3] = {r_add(mm.a3, off), mm.g3, 0.0f, mm.m3, 0.0f, 0.0f};
    outs[gid] = out_m;
}

extern "C" __global__ __launch_bounds__(64) void MeshRays(
    const MeshDispatchInfo* __restrict__ info, const MeshHeader* __restrict__ headers,
    const MeshNode* __restrict__ nodes, const MeshTriangle* __restrict__ tris,
    const MeshRayWork* __restrict__ works, MeshRayOut* __restrict__ outs) {
    __shared__ std::uint32_t stack[32][64];
    const std::uint32_t lid = __builtin_amdgcn_workitem_id_x();
    const std::uint32_t gid = __builtin_amdgcn_workgroup_id_x() * 64U + lid;
    if (gid >= info->count) return;
    MeshRayWork w = works[gid];
    MeshRayOut res{};
    if (w.mesh_shape.hull >= info->header_count) { outs[gid] = res; return; }
    MeshHeader h = headers[w.mesh_shape.hull];
    Real3 sc{h.half.x > 1.0e-6f ? w.mesh_shape.half.x / h.half.x : 1.0f,
             h.half.y > 1.0e-6f ? w.mesh_shape.half.y / h.half.y : 1.0f,
             h.half.z > 1.0e-6f ? w.mesh_shape.half.z / h.half.z : 1.0f};
    Real3 inv_s{sc.x > 1.0e-6f ? 1.0f / sc.x : 1.0f, sc.y > 1.0e-6f ? 1.0f / sc.y : 1.0f,
                sc.z > 1.0e-6f ? 1.0f / sc.z : 1.0f};
    Turn back = t_back(w.mesh_turn);
    Real3 f_sc = t_apply(back, w.from), w_sc = t_apply(back, w.way);
    Real3 from = r_sc(f_sc, inv_s), way = r_sc(w_sc, inv_s);
    Real3 inv_w{fabsf(way.x) > 1.0e-12f ? 1.0f / way.x : 1.0e12f,
                fabsf(way.y) > 1.0e-12f ? 1.0f / way.y : 1.0e12f,
                fabsf(way.z) > 1.0e-12f ? 1.0f / way.z : 1.0e12f};
    float best_t = 1.00001f; Real3 best_n{}; bool hit = false;
    int top = 0;
    if (h.node_count > 0 && ray_box_near(nodes[h.node_offset], from, inv_w, best_t) <= best_t) stack[top++][lid] = h.node_offset;
    while (top > 0) {
        MeshNode nd = nodes[stack[--top][lid]];
        std::uint32_t cnt = __float_as_uint(nd.hi_count.w);
        std::uint32_t first = __float_as_uint(nd.lo_left.w);
        if (cnt > 0) {
            for (std::uint32_t i = 0; i < cnt; ++i) {
                MeshTriangle t = tris[first + i];
                Real3 e1 = f4_r3(t.e1), e2 = f4_r3(t.e2), pv = r_cross(way, e2);
                float det = r_dot(e1, pv); if (fabsf(det) < 1.0e-10f) continue;
                float inv_d = 1.0f / det;
                Real3 tv = r_sub(from, f4_r3(t.a));
                float u = r_dot(tv, pv) * inv_d; if (u < -1.0e-5f || u > 1.00001f) continue;
                Real3 qv = r_cross(tv, e1);
                float v = r_dot(way, qv) * inv_d; if (v < -1.0e-5f || u + v > 1.00001f) continue;
                float tt = r_dot(e2, qv) * inv_d;
                if (tt >= 0.0f && tt < best_t) {
                    Real3 n = r_sc(f4_r3(t.normal), inv_s); float nl2 = r_dot(n, n);
                    if (nl2 > 1.0e-14f) { n = r_mul(n, 1.0f / sqrtf(nl2)); if (r_dot(n, w_sc) > 0.0f) n = r_neg(n); best_t = tt; best_n = n; hit = true; }
                }
            }
        } else if (top + 2 <= 32) {
            float tl = ray_box_near(nodes[first], from, inv_w, best_t);
            float tr = ray_box_near(nodes[first + 1], from, inv_w, best_t);
            if (tl <= best_t && tr <= best_t) {
                if (tl < tr) { stack[top++][lid] = first + 1; stack[top++][lid] = first; }
                else { stack[top++][lid] = first; stack[top++][lid] = first + 1; }
            } else if (tl <= best_t) stack[top++][lid] = first;
            else if (tr <= best_t) stack[top++][lid] = first + 1;
        }
    }
    if (hit && best_t <= 1.0f) { res.part = best_t; res.normal = t_apply(w.mesh_turn, best_n); res.hit = 1; }
    outs[gid] = res;
}
