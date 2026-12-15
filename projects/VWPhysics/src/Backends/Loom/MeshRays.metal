#include <metal_stdlib>
using namespace metal;

struct Real3 { float x; float y; float z; };
struct Turn { float x; float y; float z; float w; };
struct Shape { Real3 half_ext; float radius; uint sort; float reach; uint hull; float cubic_metres; };
struct MeshNode { float4 lo_left; float4 hi_count; };
struct MeshTriangle { float4 a; float4 e1; float4 e2; float4 normal; };
struct MeshHeader {
    uint node_offset, node_count, tri_offset, tri_count;
    Real3 half_ext; float reach; Real3 middle; float cubic_metres; uint vertex_count; uint pad[3];
};
struct MeshRayWork { Shape mesh_shape; Turn mesh_turn; Real3 from; float pad0; Real3 way; float pad1; };
struct MeshRayOut { float part; Real3 normal; uint hit; uint pad[3]; };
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

inline float ray_box_near(MeshNode n, float3 from, float3 inv_way, float max_t) {
    float3 t1 = (n.lo_left.xyz - from) * inv_way;
    float3 t2 = (n.hi_count.xyz - from) * inv_way;
    float3 mn = min(t1, t2), mx = max(t1, t2);
    float tmin = max3(mn.x, mn.y, mn.z);
    float tmax = min3(mx.x, mx.y, mx.z);
    if (tmax < 0.0f || tmin > tmax || tmin > max_t) return max_t + 1.0f;
    return max(tmin, 0.0f);
}

kernel void MeshRays(constant Root& root [[buffer(0)]],
                     uint gid [[thread_position_in_grid]],
                     uint lid [[thread_position_in_threadgroup]]) {
    threadgroup uint stack[32 * 64];
    device const uint64_t* tbl = reinterpret_cast<device const uint64_t*>(root.table);
    device const MeshDispatchInfo* info = reinterpret_cast<device const MeshDispatchInfo*>(tbl[0]);
    if (gid >= info->count) return;
    device const MeshHeader* headers = reinterpret_cast<device const MeshHeader*>(tbl[1]);
    device const MeshNode* nodes = reinterpret_cast<device const MeshNode*>(tbl[2]);
    device const MeshTriangle* tris = reinterpret_cast<device const MeshTriangle*>(tbl[3]);
    device const MeshRayWork* works = reinterpret_cast<device const MeshRayWork*>(tbl[4]);
    device MeshRayOut* outs = reinterpret_cast<device MeshRayOut*>(tbl[5]);

    MeshRayWork w = works[gid];
    MeshRayOut res = {0.0f, {0.0f, 0.0f, 0.0f}, 0, {0, 0, 0}};
    if (w.mesh_shape.hull >= info->header_count) { outs[gid] = res; return; }
    MeshHeader h = headers[w.mesh_shape.hull];
    float3 sc = float3(h.half_ext.x > 1.0e-6f ? w.mesh_shape.half_ext.x / h.half_ext.x : 1.0f,
                       h.half_ext.y > 1.0e-6f ? w.mesh_shape.half_ext.y / h.half_ext.y : 1.0f,
                       h.half_ext.z > 1.0e-6f ? w.mesh_shape.half_ext.z / h.half_ext.z : 1.0f);
    float3 inv_s = 1.0f / max(sc, float3(1.0e-6f));
    Turn back = turn_back(w.mesh_turn);
    float3 f_sc = turn_apply(back, to_f3(w.from)), w_sc = turn_apply(back, to_f3(w.way));
    float3 from = f_sc * inv_s, way = w_sc * inv_s;
    float3 inv_w = float3(fabs(way.x) > 1.0e-12f ? 1.0f / way.x : 1.0e12f,
                          fabs(way.y) > 1.0e-12f ? 1.0f / way.y : 1.0e12f,
                          fabs(way.z) > 1.0e-12f ? 1.0f / way.z : 1.0e12f);
    float best_t = 1.00001f; float3 best_n = float3(0.0f); bool hit = false;
    int top = 0;
    if (h.node_count > 0 && ray_box_near(nodes[h.node_offset], from, inv_w, best_t) <= best_t)
        stack[(top++) * 64 + lid] = h.node_offset;
    while (top > 0) {
        MeshNode nd = nodes[stack[(--top) * 64 + lid]];
        uint cnt = as_type<uint>(nd.hi_count.w);
        uint first = as_type<uint>(nd.lo_left.w);
        if (cnt > 0) {
            for (uint i = 0; i < cnt; ++i) {
                MeshTriangle t = tris[first + i];
                float3 e1 = t.e1.xyz, e2 = t.e2.xyz, pv = cross(way, e2);
                float det = dot(e1, pv); if (fabs(det) < 1.0e-10f) continue;
                float inv_d = 1.0f / det;
                float3 tv = from - t.a.xyz;
                float u = dot(tv, pv) * inv_d; if (u < -1.0e-5f || u > 1.00001f) continue;
                float3 qv = cross(tv, e1);
                float v = dot(way, qv) * inv_d; if (v < -1.0e-5f || u + v > 1.00001f) continue;
                float tt = dot(e2, qv) * inv_d;
                if (tt >= 0.0f && tt < best_t) {
                    float3 n = t.normal.xyz * inv_s; float nl2 = dot(n, n);
                    if (nl2 > 1.0e-14f) { n /= sqrt(nl2); if (dot(n, w_sc) > 0.0f) n = -n; best_t = tt; best_n = n; hit = true; }
                }
            }
        } else if (top + 2 <= 32) {
            float tl = ray_box_near(nodes[first], from, inv_w, best_t);
            float tr = ray_box_near(nodes[first + 1], from, inv_w, best_t);
            if (tl <= best_t && tr <= best_t) {
                if (tl < tr) { stack[(top++) * 64 + lid] = first + 1; stack[(top++) * 64 + lid] = first; }
                else { stack[(top++) * 64 + lid] = first; stack[(top++) * 64 + lid] = first + 1; }
            } else if (tl <= best_t) stack[(top++) * 64 + lid] = first;
            else if (tr <= best_t) stack[(top++) * 64 + lid] = first + 1;
        }
    }
    if (hit && best_t <= 1.0f) { res.part = best_t; res.normal = to_r3(turn_apply(w.mesh_turn, best_n)); res.hit = 1; }
    outs[gid] = res;
}
