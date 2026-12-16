#pragma once

#include <VWPhysics/Contacts/Manifold.hpp>
#include <VWPhysics/Core/Real3.hpp>
#include <VWPhysics/Core/Turn.hpp>
#include <VWPhysics/Shapes/MeshBvh.hpp>
#include <VWPhysics/Shapes/Shape.hpp>

#include <cmath>
#include <cstdint>

namespace vw::physics {

/// Scale factors of a `ShapeSort::Mesh` instance relative to its `MeshHeader`.
[[nodiscard]] inline Real3 mesh_scale(const Shape& shape, const MeshHeader& header) {
    return {header.half.x > 1.0e-6F ? shape.half.x / header.half.x : 1.0F,
            header.half.y > 1.0e-6F ? shape.half.y / header.half.y : 1.0F,
            header.half.z > 1.0e-6F ? shape.half.z / header.half.z : 1.0F};
}

[[nodiscard]] inline Real3 scale_vec(const Real3& v, const Real3& s) {
    return {v.x * s.x, v.y * s.y, v.z * s.z};
}

/// Exact closest point on triangle `(a, a + e1, a + e2)` to point `p` (Ericson §5.1.5).
[[nodiscard]] inline Real3 closest_point_on_tri(const Real3& p, const Real3& a, const Real3& e1,
                                                const Real3& e2) {
    const Real3 ap = p - a;
    const float d1 = e1.dot(ap);
    const float d2 = e2.dot(ap);
    if (d1 <= 0.0F && d2 <= 0.0F) {
        return a;
    }
    const Real3 b = a + e1;
    const Real3 bp = p - b;
    const float d3 = e1.dot(bp);
    const float d4 = e2.dot(bp);
    if (d3 >= 0.0F && d4 <= d3) {
        return b;
    }
    const float vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0F && d1 >= 0.0F && d3 <= 0.0F) {
        const float v = d1 / (d1 - d3);
        return a + e1 * v;
    }
    const Real3 c = a + e2;
    const Real3 cp = p - c;
    const float d5 = e1.dot(cp);
    const float d6 = e2.dot(cp);
    if (d6 >= 0.0F && d5 <= d6) {
        return c;
    }
    const float vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0F && d2 >= 0.0F && d6 <= 0.0F) {
        const float w = d2 / (d2 - d6);
        return a + e2 * w;
    }
    const float va = d3 * d6 - d5 * d4;
    if (va <= 0.0F && (d4 - d3) >= 0.0F && (d5 - d6) >= 0.0F) {
        const float w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
        return b + (c - b) * w;
    }
    const float denom = 1.0F / (va + vb + vc);
    const float v = vb * denom;
    const float w = vc * denom;
    return a + e1 * v + e2 * w;
}

/// Closest point pair between segment `(p0, p1)` and triangle `(a, a + e1, a + e2)`.
inline void closest_segment_tri(const Real3& p0, const Real3& p1, const Real3& a, const Real3& e1,
                                const Real3& e2, const Real3& n, Real3& out_seg, Real3& out_tri) {
    const Real3 seg = p1 - p0;
    const float seg_len2 = seg.dot(seg);
    if (seg_len2 < 1.0e-10F) {
        out_seg = p0;
        out_tri = closest_point_on_tri(p0, a, e1, e2);
        return;
    }
    // Check segment-plane intersection first (zero distance if segment pierces triangle).
    const float denom = n.dot(seg);
    float best_d2 = 1.0e30F;
    auto consider = [&](const Real3& s_pt) {
        const Real3 t_pt = closest_point_on_tri(s_pt, a, e1, e2);
        const Real3 diff = s_pt - t_pt;
        const float d2 = diff.dot(diff);
        if (d2 < best_d2) {
            best_d2 = d2;
            out_seg = s_pt;
            out_tri = t_pt;
        }
    };
    consider(p0);
    consider(p1);
    if (std::fabs(denom) > 1.0e-7F) {
        const float t = n.dot(a - p0) / denom;
        if (t > 0.0F && t < 1.0F) {
            consider(p0 + seg * t);
        }
    }
    // Check closest points between segment and the 3 triangle edges.
    const Real3 verts[3] = {a, a + e1, a + e2};
    for (int edge = 0; edge < 3; ++edge) {
        const Real3 q0 = verts[edge];
        const Real3 q1 = verts[(edge + 1) % 3];
        const Real3 e = q1 - q0;
        const Real3 r = p0 - q0;
        const float a_dot = seg_len2;
        const float e_dot = e.dot(e);
        const float b_dot = seg.dot(e);
        const float c_dot = seg.dot(r);
        const float f_dot = e.dot(r);
        const float det = a_dot * e_dot - b_dot * b_dot;
        float s = 0.0F;
        if (det > 1.0e-10F) {
            s = (b_dot * f_dot - c_dot * e_dot) / det;
            s = s < 0.0F ? 0.0F : (s > 1.0F ? 1.0F : s);
        }
        float u = (b_dot * s + f_dot) / (e_dot > 1.0e-10F ? e_dot : 1.0F);
        if (u < 0.0F) {
            u = 0.0F;
            s = -c_dot / a_dot;
            s = s < 0.0F ? 0.0F : (s > 1.0F ? 1.0F : s);
        } else if (u > 1.0F) {
            u = 1.0F;
            s = (b_dot - c_dot) / a_dot;
            s = s < 0.0F ? 0.0F : (s > 1.0F ? 1.0F : s);
        }
        const Real3 sp = p0 + seg * s;
        const Real3 tp = q0 + e * u;
        const Real3 diff = sp - tp;
        const float d2 = diff.dot(diff);
        if (d2 < best_d2) {
            best_d2 = d2;
            out_seg = sp;
            out_tri = tp;
        }
    }
}

/// Ray vs AABB slab test returning entry `t` in `[0, max_t]`, or `max_t + 1` on miss.
[[nodiscard]] inline float ray_box_near(const MeshNode& node, const Real3& from,
                                        const Real3& inv_way, float max_t) {
    const float tx1 = (node.min_x - from.x) * inv_way.x;
    const float tx2 = (node.max_x - from.x) * inv_way.x;
    float tmin = tx1 < tx2 ? tx1 : tx2;
    float tmax = tx1 < tx2 ? tx2 : tx1;
    const float ty1 = (node.min_y - from.y) * inv_way.y;
    const float ty2 = (node.max_y - from.y) * inv_way.y;
    const float ty_lo = ty1 < ty2 ? ty1 : ty2;
    const float ty_hi = ty1 < ty2 ? ty2 : ty1;
    tmin = tmin > ty_lo ? tmin : ty_lo;
    tmax = tmax < ty_hi ? tmax : ty_hi;
    const float tz1 = (node.min_z - from.z) * inv_way.z;
    const float tz2 = (node.max_z - from.z) * inv_way.z;
    const float tz_lo = tz1 < tz2 ? tz1 : tz2;
    const float tz_hi = tz1 < tz2 ? tz2 : tz1;
    tmin = tmin > tz_lo ? tmin : tz_lo;
    tmax = tmax < tz_hi ? tmax : tz_hi;
    if (tmax < 0.0F || tmin > tmax || tmin > max_t) {
        return max_t + 1.0F;
    }
    return tmin > 0.0F ? tmin : 0.0F;
}

/// Iterative near-child-first BVH ray cast in mesh-local scaled space.
/// Double-sided: orients hit normal opposite to `way` so interiors (cockpits, walls, floors)
/// work identically from outside and inside.
[[nodiscard]] inline bool mesh_ray_bvh(const MeshHeader& header, const MeshNode* nodes,
                                       const MeshTriangle* triangles, const Real3& scale,
                                       const Real3& from_scaled, const Real3& way_scaled,
                                       float& best_t, Real3& best_normal,
                                       std::uint32_t* out_part_id = nullptr,
                                       std::uint64_t skip_parts_mask = 0) {
    if (header.node_count == 0) {
        return false;
    }
    const Real3 inv_scale{scale.x > 1.0e-6F ? 1.0F / scale.x : 1.0F,
                          scale.y > 1.0e-6F ? 1.0F / scale.y : 1.0F,
                          scale.z > 1.0e-6F ? 1.0F / scale.z : 1.0F};
    const Real3 from = scale_vec(from_scaled, inv_scale);
    const Real3 way = scale_vec(way_scaled, inv_scale);
    auto safe_inv = [](float v) { return std::fabs(v) > 1.0e-12F ? 1.0F / v : 1.0e12F; };
    const Real3 inv_way{safe_inv(way.x), safe_inv(way.y), safe_inv(way.z)};

    best_t = 1.00001F;
    bool hit = false;
    std::uint32_t stack[64];
    int top = 0;
    const auto root = header.node_offset;
    if (ray_box_near(nodes[root], from, inv_way, best_t) <= best_t) {
        stack[top++] = root;
    }
    while (top > 0) {
        const auto& node = nodes[stack[--top]];
        if (node.count > 0) {
            for (std::uint32_t i = 0; i < node.count; ++i) {
                const auto& tri = triangles[node.first_or_left + i];
                if (skip_parts_mask != 0U && tri.part_id > 0U && tri.part_id < 64U &&
                    ((skip_parts_mask >> tri.part_id) & 1ULL) != 0U) continue;
                const Real3 pvec = way.cross(tri.e2);
                const float det = tri.e1.dot(pvec);
                if (std::fabs(det) < 1.0e-10F) continue;
                const float inv_det = 1.0F / det;
                const Real3 tvec = from - tri.a;
                const float u = tvec.dot(pvec) * inv_det;
                if (u < -1.0e-5F || u > 1.00001F) continue;
                const Real3 qvec = tvec.cross(tri.e1);
                const float v = way.dot(qvec) * inv_det;
                if (v < -1.0e-5F || u + v > 1.00001F) continue;
                const float t = tri.e2.dot(qvec) * inv_det;
                if (t >= 0.0F && t < best_t) {
                    best_t = t;
                    Real3 n = scale_vec(tri.normal, inv_scale);
                    const float n_len = n.length();
                    if (n_len > 1.0e-7F) {
                        n = n * (1.0F / n_len);
                        if (n.dot(way_scaled) > 0.0F) n = -n;
                        best_normal = n;
                        if (out_part_id != nullptr) *out_part_id = tri.part_id;
                        hit = true;
                    }
                }
            }
        } else if (top + 2 <= 64) {
            const auto left = node.first_or_left;
            const float tl = ray_box_near(nodes[left], from, inv_way, best_t);
            const float tr = ray_box_near(nodes[left + 1], from, inv_way, best_t);
            if (tl <= best_t && tr <= best_t) {
                if (tl < tr) { stack[top++] = left + 1; stack[top++] = left; }
                else { stack[top++] = left; stack[top++] = left + 1; }
            } else if (tl <= best_t) { stack[top++] = left; }
            else if (tr <= best_t) { stack[top++] = left + 1; }
        }
    }
    return hit && best_t <= 1.0F;
}

}  // namespace vw::physics
