#include <metal_stdlib>
using namespace metal;

struct Real3 { float x; float y; float z; };
struct Turn { float x; float y; float z; float w; };
struct Shape { Real3 half_ext; float radius; uint sort; float reach; uint hull; float cubic_metres; };
struct TouchPoint { Real3 arm; float gap; float pressed; uint mark; float strongest; float apart; };
struct Manifold {
    Real3 normal; uint count; Real3 offset; float friction;
    Real3 dragged; float twisted; float bounce; float rolling; float unused[2];
    TouchPoint points[4];
};
struct MeshNode { float4 lo_left; float4 hi_count; };
struct MeshTriangle { float4 a; float4 e1; float4 e2; float4 normal; };
struct MeshHeader {
    uint node_offset, node_count, tri_offset, tri_count;
    Real3 half_ext; float reach; Real3 middle; float cubic_metres; uint vertex_count; uint pad[3];
};
struct MeshPairWork {
    Shape mesh_shape; Turn mesh_turn; Shape other_shape; Turn other_turn;
    Real3 offset; float margin; uint flipped; uint pad[3];
};
struct MeshDispatchInfo { uint count, header_count, hull_count, pad; };
struct Root { uint64_t table; uint64_t pad[3]; };

inline float3 to_f3(Real3 v) { return float3(v.x, v.y, v.z); }
inline Real3 to_r3(float3 v) { return {v.x, v.y, v.z}; }
inline float3 turn_apply(Turn q, float3 v) {
    float3 u(q.x, q.y, q.z);
    float3 t = 2.0f * cross(u, v);
    return v + q.w * t + cross(u, t);
}
inline Turn turn_back(Turn q) { return {-q.x, -q.y, -q.z, q.w}; }
inline Turn turn_mul(Turn a, Turn b) {
    Turn r = {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
              a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
    float inv = rsqrt(r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w);
    return {r.x * inv, r.y * inv, r.z * inv, r.w * inv};
}

inline float3 closest_pt_tri(float3 p, float3 a, float3 e1, float3 e2) {
    float3 ap = p - a;
    float d1 = dot(e1, ap), d2 = dot(e2, ap);
    if (d1 <= 0.0f && d2 <= 0.0f) return a;
    float3 b = a + e1, bp = p - b;
    float d3 = dot(e1, bp), d4 = dot(e2, bp);
    if (d3 >= 0.0f && d4 <= d3) return b;
    float vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f) return a + e1 * (d1 / (d1 - d3));
    float3 c = a + e2, cp = p - c;
    float d5 = dot(e1, cp), d6 = dot(e2, cp);
    if (d6 >= 0.0f && d5 <= d6) return c;
    float vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f) return a + e2 * (d2 / (d2 - d6));
    float va = d3 * d6 - d5 * d4;
    if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f)
        return b + (c - b) * ((d4 - d3) / ((d4 - d3) + (d5 - d6)));
    float denom = 1.0f / (va + vb + vc);
    return a + e1 * (vb * denom) + e2 * (vc * denom);
}

inline void seg_edge(float3 p0, float3 seg, float seg2, float3 q0, float3 q1,
                     thread float& best, thread float3& os, thread float3& ot) {
    float3 e = q1 - q0, r = p0 - q0;
    float ed = dot(e, e), bd = dot(seg, e), cd = dot(seg, r), fd = dot(e, r);
    float det = seg2 * ed - bd * bd;
    float s = det > 1.0e-10f ? clamp((bd * fd - cd * ed) / det, 0.0f, 1.0f) : 0.0f;
    float u = (bd * s + fd) / (ed > 1.0e-10f ? ed : 1.0f);
    if (u < 0.0f) { u = 0.0f; s = clamp(-cd / seg2, 0.0f, 1.0f); }
    else if (u > 1.0f) { u = 1.0f; s = clamp((bd - cd) / seg2, 0.0f, 1.0f); }
    float3 sp = p0 + seg * s, tp = q0 + e * u, d = sp - tp;
    float d2 = dot(d, d);
    if (d2 < best) { best = d2; os = sp; ot = tp; }
}

inline void closest_seg_tri(float3 p0, float3 p1, float3 a, float3 e1, float3 e2, float3 n,
                            thread float3& out_s, thread float3& out_t) {
    float3 seg = p1 - p0;
    float seg2 = dot(seg, seg);
    if (seg2 < 1.0e-10f) { out_s = p0; out_t = closest_pt_tri(p0, a, e1, e2); return; }
    float3 tp0 = closest_pt_tri(p0, a, e1, e2); float3 d = p0 - tp0;
    float best = dot(d, d); out_s = p0; out_t = tp0;
    float3 tp1 = closest_pt_tri(p1, a, e1, e2); d = p1 - tp1;
    float d2 = dot(d, d); if (d2 < best) { best = d2; out_s = p1; out_t = tp1; }
    float denom = dot(n, seg);
    if (fabs(denom) > 1.0e-7f) {
        float t = dot(n, a - p0) / denom;
        if (t > 0.0f && t < 1.0f) {
            float3 pm = p0 + seg * t, tpm = closest_pt_tri(pm, a, e1, e2);
            d = pm - tpm; d2 = dot(d, d);
            if (d2 < best) { best = d2; out_s = pm; out_t = tpm; }
        }
    }
    float3 b = a + e1, c = a + e2;
    seg_edge(p0, seg, seg2, a, b, best, out_s, out_t);
    seg_edge(p0, seg, seg2, b, c, best, out_s, out_t);
    seg_edge(p0, seg, seg2, c, a, best, out_s, out_t);
}

inline bool box_hits_node(MeshNode n, float3 lo, float3 hi) {
    return all(n.hi_count.xyz >= lo) && all(n.lo_left.xyz <= hi);
}

struct MiniManifold {
    float3 normal; float deepest; uint count;
    float3 a0, a1, a2, a3; float g0, g1, g2, g3; uint m0, m1, m2, m3;
};

inline void mini_add(thread MiniManifold& m, float3 arm, float gap, uint mark, float3 n) {
    if (gap < m.deepest) { m.deepest = gap; m.normal = n; }
    if (m.count > 0 && dot(m.a0 - arm, m.a0 - arm) < 0.0004f) { if (gap < m.g0) { m.a0 = arm; m.g0 = gap; m.m0 = mark; } return; }
    if (m.count > 1 && dot(m.a1 - arm, m.a1 - arm) < 0.0004f) { if (gap < m.g1) { m.a1 = arm; m.g1 = gap; m.m1 = mark; } return; }
    if (m.count > 2 && dot(m.a2 - arm, m.a2 - arm) < 0.0004f) { if (gap < m.g2) { m.a2 = arm; m.g2 = gap; m.m2 = mark; } return; }
    if (m.count > 3 && dot(m.a3 - arm, m.a3 - arm) < 0.0004f) { if (gap < m.g3) { m.a3 = arm; m.g3 = gap; m.m3 = mark; } return; }
    if (m.count < 4) {
        if (m.count == 0) { m.a0 = arm; m.g0 = gap; m.m0 = mark; }
        else if (m.count == 1) { m.a1 = arm; m.g1 = gap; m.m1 = mark; }
        else if (m.count == 2) { m.a2 = arm; m.g2 = gap; m.m2 = mark; }
        else { m.a3 = arm; m.g3 = gap; m.m3 = mark; }
        ++m.count;
        return;
    }
    uint w = 0; float wg = m.g0;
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

kernel void MeshContacts(constant Root& root [[buffer(0)]],
                         uint gid [[thread_position_in_grid]],
                         uint lid [[thread_position_in_threadgroup]]) {
    threadgroup uint stack[32 * 64];
    device const uint64_t* tbl = reinterpret_cast<device const uint64_t*>(root.table);
    device const MeshDispatchInfo* info = reinterpret_cast<device const MeshDispatchInfo*>(tbl[0]);
    if (gid >= info->count) return;
    device const MeshHeader* headers = reinterpret_cast<device const MeshHeader*>(tbl[1]);
    device const MeshNode* nodes = reinterpret_cast<device const MeshNode*>(tbl[2]);
    device const MeshTriangle* tris = reinterpret_cast<device const MeshTriangle*>(tbl[3]);
    device const MeshPairWork* works = reinterpret_cast<device const MeshPairWork*>(tbl[5]);
    device Manifold* outs = reinterpret_cast<device Manifold*>(tbl[6]);

    MeshPairWork w = works[gid];
    if (w.mesh_shape.hull >= info->header_count) { outs[gid].count = 0; outs[gid].offset = w.offset; return; }
    MeshHeader h = headers[w.mesh_shape.hull];
    float3 sc = float3(h.half_ext.x > 1.0e-6f ? w.mesh_shape.half_ext.x / h.half_ext.x : 1.0f,
                       h.half_ext.y > 1.0e-6f ? w.mesh_shape.half_ext.y / h.half_ext.y : 1.0f,
                       h.half_ext.z > 1.0e-6f ? w.mesh_shape.half_ext.z / h.half_ext.z : 1.0f);
    float3 inv_s = 1.0f / max(sc, float3(1.0e-6f));
    Turn back = turn_back(w.mesh_turn);
    float3 off_local = turn_apply(back, to_f3(w.flipped ? Real3{-w.offset.x, -w.offset.y, -w.offset.z} : w.offset));

    uint sort = w.other_shape.sort;
    bool is_round = (sort == 0 || sort == 2);
    float3 p0 = off_local, p1 = off_local, bx = float3(0.0f), by = float3(0.0f), bz = float3(0.0f);
    float reach = w.other_shape.radius + w.margin;
    float reach2 = reach * reach;
    float3 q_lo, q_hi;
    if (is_round) {
        float3 ax = sort == 2 ? turn_apply(back, turn_apply(w.other_turn, float3(0.0f, w.other_shape.half_ext.y, 0.0f))) : float3(0.0f);
        p0 = off_local - ax; p1 = off_local + ax;
        q_lo = min(p0, p1) - reach; q_hi = max(p0, p1) + reach;
    } else {
        Turn rel = turn_mul(back, w.other_turn);
        float3 bh = to_f3(w.other_shape.half_ext);
        bx = turn_apply(rel, float3(bh.x, 0.0f, 0.0f));
        by = turn_apply(rel, float3(0.0f, bh.y, 0.0f));
        bz = turn_apply(rel, float3(0.0f, 0.0f, bh.z));
        float3 ext = fabs(bx) + fabs(by) + fabs(bz) + (w.margin + 0.02f);
        q_lo = off_local - ext; q_hi = off_local + ext;
    }
    float3 lo = q_lo * inv_s, hi = q_hi * inv_s;
    MiniManifold mm; mm.normal = float3(0.0f); mm.deepest = 1.0e30f; mm.count = 0;
    int top = 0;
    if (h.node_count > 0 && box_hits_node(nodes[h.node_offset], lo, hi)) stack[(top++) * 64 + lid] = h.node_offset;
    while (top > 0) {
        MeshNode nd = nodes[stack[(--top) * 64 + lid]];
        uint cnt = as_type<uint>(nd.hi_count.w);
        uint first = as_type<uint>(nd.lo_left.w);
        if (cnt > 0) {
            for (uint i = 0; i < cnt; ++i) {
                uint ti = first + i;
                MeshTriangle t = tris[ti];
                float3 a = t.a.xyz * sc, n = t.normal.xyz * inv_s;
                float nl2 = dot(n, n); if (nl2 < 1.0e-14f) continue;
                n /= sqrt(nl2);
                if (is_round) {
                    float d0 = dot(n, p0 - a);
                    if (sort == 0) {
                        if (fabs(d0) > reach) continue;
                        float3 tp = closest_pt_tri(p0, a, t.e1.xyz * sc, t.e2.xyz * sc);
                        float3 d = p0 - tp; float d2 = dot(d, d);
                        if (d2 > reach2) continue;
                        float dist = sqrt(d2);
                        float3 dl = dist > 1.0e-6f ? d / dist : (d0 >= 0.0f ? n : -n);
                        float gap = dist - w.other_shape.radius;
                        if (gap <= w.margin) mini_add(mm, turn_apply(w.mesh_turn, tp), gap, ti, turn_apply(w.mesh_turn, dl));
                    } else {
                        float d1 = dot(n, p1 - a);
                        if ((d0 > reach && d1 > reach) || (d0 < -reach && d1 < -reach)) continue;
                        float3 sp, tp; closest_seg_tri(p0, p1, a, t.e1.xyz * sc, t.e2.xyz * sc, n, sp, tp);
                        float3 d = sp - tp; float d2 = dot(d, d);
                        if (d2 > reach2) continue;
                        float dist = sqrt(d2);
                        float3 dl = dist > 1.0e-6f ? d / dist : (dot(n, off_local - a) >= 0.0f ? n : -n);
                        float gap = dist - w.other_shape.radius;
                        if (gap <= w.margin) mini_add(mm, turn_apply(w.mesh_turn, tp), gap, ti, turn_apply(w.mesh_turn, dl));
                    }
                } else {
                    float sdc = dot(n, off_local - a);
                    if (sdc < 0.0f) { n = -n; sdc = -sdc; }
                    float rproj = fabs(dot(n, bx)) + fabs(dot(n, by)) + fabs(dot(n, bz));
                    if (sdc - rproj > w.margin) continue;
                    float3 e1 = t.e1.xyz * sc, e2 = t.e2.xyz * sc;
                    float lim = w.margin + 0.02f, lim2 = lim * lim, min_sd = -0.05f - w.other_shape.reach;
                    for (uint pi = 0; pi < 8; ++pi) {
                        float3 pr = off_local + ((pi & 4u) ? bx : -bx) + ((pi & 2u) ? by : -by) + ((pi & 1u) ? bz : -bz);
                        float sd = dot(n, pr - a);
                        if (sd > w.margin || sd < min_sd) continue;
                        float3 cp = closest_pt_tri(pr, a, e1, e2);
                        float3 lat = (pr - n * sd) - cp;
                        if (dot(lat, lat) <= lim2)
                            mini_add(mm, turn_apply(w.mesh_turn, cp), sd, (ti << 5u) | pi, turn_apply(w.mesh_turn, n));
                    }
                }
            }
        } else if (top + 2 <= 32) {
            if (box_hits_node(nodes[first], lo, hi)) stack[(top++) * 64 + lid] = first;
            if (box_hits_node(nodes[first + 1], lo, hi)) stack[(top++) * 64 + lid] = first + 1;
        }
    }
    if (mm.count == 0) { outs[gid].count = 0; outs[gid].offset = w.offset; return; }
    Manifold out_m = {};
    out_m.offset = w.offset; out_m.count = mm.count;
    float3 off = w.flipped ? to_f3(w.offset) : float3(0.0f);
    out_m.normal = to_r3(w.flipped ? -mm.normal : mm.normal);
    if (mm.count > 0) out_m.points[0] = {to_r3(mm.a0 + off), mm.g0, 0.0f, mm.m0, 0.0f, 0.0f};
    if (mm.count > 1) out_m.points[1] = {to_r3(mm.a1 + off), mm.g1, 0.0f, mm.m1, 0.0f, 0.0f};
    if (mm.count > 2) out_m.points[2] = {to_r3(mm.a2 + off), mm.g2, 0.0f, mm.m2, 0.0f, 0.0f};
    if (mm.count > 3) out_m.points[3] = {to_r3(mm.a3 + off), mm.g3, 0.0f, mm.m3, 0.0f, 0.0f};
    outs[gid] = out_m;
}
