#pragma once

#include <VWPhysics/Contacts/Manifold.hpp>
#include <VWPhysics/Contacts/MeshKernelMath.hpp>
#include <VWPhysics/Shapes/Hull.hpp>
#include <VWPhysics/Shapes/MeshBvh.hpp>
#include <VWPhysics/Shapes/Shape.hpp>

#include <cmath>
#include <cstdint>

namespace vw::physics {

[[nodiscard]] inline bool box_overlaps_node(const MeshNode& node, const Real3& low,
                                            const Real3& high) {
    return node.max_x >= low.x && node.min_x <= high.x && node.max_y >= low.y &&
           node.min_y <= high.y && node.max_z >= low.z && node.min_z <= high.z;
}

inline void add_mesh_contact(Manifold& m, const Real3& arm, float gap, std::uint32_t mark,
                             const Real3& normal, float& deepest_gap) {
    if (gap < deepest_gap) {
        deepest_gap = gap;
        m.normal = normal;
    }
    constexpr float kSameSq = 0.02F * 0.02F;
    for (std::uint32_t i = 0; i < m.count; ++i) {
        const Real3 d = m.points[i].arm - arm;
        if (d.dot(d) < kSameSq) {
            if (gap < m.points[i].gap) {
                m.points[i].arm = arm;
                m.points[i].gap = gap;
                m.points[i].mark = mark;
            }
            return;
        }
    }
    if (m.count < Manifold::kMostPoints) {
        m.points[m.count++] = {arm, gap, 0.0F, mark, 0.0F, 0.0F};
        return;
    }
    std::uint32_t worst = 0;
    for (std::uint32_t i = 1; i < Manifold::kMostPoints; ++i)
        if (m.points[i].gap > m.points[worst].gap) worst = i;
    if (gap < m.points[worst].gap) m.points[worst] = {arm, gap, 0.0F, mark, 0.0F, 0.0F};
}

[[nodiscard]] inline bool mesh_touch_round(const MeshHeader& header, const MeshNode* nodes,
                                           const MeshTriangle* triangles, const Real3& scale,
                                           const Turn& mesh_turn, const Shape& round_b,
                                           const Turn& turn_b, float margin, Manifold& manifold) {
    const Turn back = mesh_turn.back();
    const Real3 center_local = back.apply(manifold.offset);
    const bool is_sphere = round_b.sort == ShapeSort::Ball;
    const Real3 axis_local =
        is_sphere ? Real3{} : back.apply(turn_b.apply({0.0F, round_b.half.y, 0.0F}));
    const Real3 p0 = center_local - axis_local;
    const Real3 p1 = center_local + axis_local;
    const float reach = round_b.radius + margin;
    const Real3 inv_s{scale.x > 1.0e-6F ? 1.0F / scale.x : 1.0F,
                      scale.y > 1.0e-6F ? 1.0F / scale.y : 1.0F,
                      scale.z > 1.0e-6F ? 1.0F / scale.z : 1.0F};
    const Real3 q_low{(p0.x < p1.x ? p0.x : p1.x) - reach, (p0.y < p1.y ? p0.y : p1.y) - reach,
                      (p0.z < p1.z ? p0.z : p1.z) - reach};
    const Real3 q_high{(p0.x > p1.x ? p0.x : p1.x) + reach, (p0.y > p1.y ? p0.y : p1.y) + reach,
                       (p0.z > p1.z ? p0.z : p1.z) + reach};
    const Real3 low = scale_vec(q_low, inv_s);
    const Real3 high = scale_vec(q_high, inv_s);

    manifold.count = 0;
    float deepest = 1.0e30F;
    const float reach_sq = reach * reach;
    std::uint32_t stack[32];
    int top = 0;
    if (header.node_count > 0 && box_overlaps_node(nodes[header.node_offset], low, high)) {
        stack[top++] = header.node_offset;
    }
    while (top > 0) {
        const auto& node = nodes[stack[--top]];
        if (node.count > 0) {
            for (std::uint32_t i = 0; i < node.count; ++i) {
                const auto tri_idx = node.first_or_left + i;
                const auto& t = triangles[tri_idx];
                const Real3 a = scale_vec(t.a, scale);
                Real3 n = scale_vec(t.normal, inv_s);
                const float n_len = n.length();
                if (n_len < 1.0e-7F) continue;
                n = n * (1.0F / n_len);
                const float d0 = n.dot(p0 - a);
                Real3 seg_pt = p0, tri_pt{};
                if (is_sphere) {
                    if (std::fabs(d0) > reach) continue;
                    tri_pt = closest_point_on_tri(p0, a, scale_vec(t.e1, scale), scale_vec(t.e2, scale));
                } else {
                    const float d1 = n.dot(p1 - a);
                    if ((d0 > reach && d1 > reach) || (d0 < -reach && d1 < -reach)) continue;
                    closest_segment_tri(p0, p1, a, scale_vec(t.e1, scale), scale_vec(t.e2, scale), n, seg_pt, tri_pt);
                }
                const Real3 diff = seg_pt - tri_pt;
                const float d2 = diff.dot(diff);
                if (d2 > reach_sq) continue;
                const float dist = std::sqrt(d2);
                const Real3 dir_local =
                    dist > 1.0e-6F ? diff * (1.0F / dist)
                                   : (n.dot(center_local - a) >= 0.0F ? n : -n);
                const float gap = dist - round_b.radius;
                if (gap <= margin) {
                    add_mesh_contact(manifold, mesh_turn.apply(tri_pt), gap, tri_idx,
                                     mesh_turn.apply(dir_local), deepest);
                }
            }
        } else if (top + 2 <= 32) {
            const auto left = node.first_or_left;
            if (box_overlaps_node(nodes[left], low, high)) stack[top++] = left;
            if (box_overlaps_node(nodes[left + 1], low, high)) stack[top++] = left + 1;
        }
    }
    return manifold.count > 0;
}

[[nodiscard]] inline bool mesh_touch_poly(const MeshHeader& header, const MeshNode* nodes,
                                          const MeshTriangle* triangles, const Real3& scale,
                                          const Turn& mesh_turn, const Shape& b, const Turn& turn_b,
                                          Hulls hulls, float margin, Manifold& manifold) {
    const Turn back = mesh_turn.back();
    const Turn rel_turn = (back * turn_b).normalized();
    const Real3 center_local = back.apply(manifold.offset);
    Real3 probes[32];
    std::uint32_t probe_count = 0;
    const bool is_hull = b.sort == ShapeSort::Hull && b.hull < hulls.size();
    Real3 bx{}, by{}, bz{};
    Real3 q_low{}, q_high{};
    const float pad = margin + 0.02F;
    if (is_hull) {
        const auto& hull = hulls[b.hull];
        const auto n = hull.corner_count < 32 ? hull.corner_count : 32U;
        for (std::uint32_t i = 0; i < n; ++i) {
            probes[probe_count++] = center_local + rel_turn.apply(hull.corners[i] * b.radius);
        }
        q_low = q_high = probes[0];
        for (std::uint32_t i = 1; i < probe_count; ++i) {
            if (probes[i].x < q_low.x) q_low.x = probes[i].x;
            if (probes[i].y < q_low.y) q_low.y = probes[i].y;
            if (probes[i].z < q_low.z) q_low.z = probes[i].z;
            if (probes[i].x > q_high.x) q_high.x = probes[i].x;
            if (probes[i].y > q_high.y) q_high.y = probes[i].y;
            if (probes[i].z > q_high.z) q_high.z = probes[i].z;
        }
        q_low = q_low - Real3{pad, pad, pad};
        q_high = q_high + Real3{pad, pad, pad};
    } else {
        bx = rel_turn.apply({b.half.x, 0.0F, 0.0F});
        by = rel_turn.apply({0.0F, b.half.y, 0.0F});
        bz = rel_turn.apply({0.0F, 0.0F, b.half.z});
        const Real3 ext{std::fabs(bx.x) + std::fabs(by.x) + std::fabs(bz.x) + pad,
                        std::fabs(bx.y) + std::fabs(by.y) + std::fabs(bz.y) + pad,
                        std::fabs(bx.z) + std::fabs(by.z) + std::fabs(bz.z) + pad};
        q_low = center_local - ext;
        q_high = center_local + ext;
        for (std::uint32_t pi = 0; pi < 8; ++pi) {
            probes[probe_count++] =
                center_local + ((pi & 4U) ? bx : -bx) + ((pi & 2U) ? by : -by) +
                ((pi & 1U) ? bz : -bz);
        }
    }
    const Real3 inv_s{scale.x > 1.0e-6F ? 1.0F / scale.x : 1.0F,
                      scale.y > 1.0e-6F ? 1.0F / scale.y : 1.0F,
                      scale.z > 1.0e-6F ? 1.0F / scale.z : 1.0F};
    const Real3 low = scale_vec(q_low, inv_s);
    const Real3 high = scale_vec(q_high, inv_s);
    manifold.count = 0;
    float deepest = 1.0e30F;
    const float lim2 = pad * pad;
    const float min_sd = -0.05F - b.reach;
    std::uint32_t stack[32];
    int top = 0;
    if (header.node_count > 0 && box_overlaps_node(nodes[header.node_offset], low, high)) {
        stack[top++] = header.node_offset;
    }
    while (top > 0) {
        const auto& node = nodes[stack[--top]];
        if (node.count > 0) {
            for (std::uint32_t i = 0; i < node.count; ++i) {
                const auto tri_idx = node.first_or_left + i;
                const auto& t = triangles[tri_idx];
                const Real3 a = scale_vec(t.a, scale);
                Real3 n = scale_vec(t.normal, inv_s);
                const float n_len = n.length();
                if (n_len < 1.0e-7F) continue;
                n = n * (1.0F / n_len);
                float sdc = n.dot(center_local - a);
                if (sdc < 0.0F) { n = -n; sdc = -sdc; }
                if (!is_hull) {
                    const float rproj =
                        std::fabs(n.dot(bx)) + std::fabs(n.dot(by)) + std::fabs(n.dot(bz));
                    if (sdc - rproj > margin) continue;
                }
                const Real3 e1 = scale_vec(t.e1, scale);
                const Real3 e2 = scale_vec(t.e2, scale);
                for (std::uint32_t p_i = 0; p_i < probe_count; ++p_i) {
                    const Real3& p = probes[p_i];
                    const float sd = n.dot(p - a);
                    if (sd > margin || sd < min_sd) continue;
                    const Real3 cp = closest_point_on_tri(p, a, e1, e2);
                    const Real3 lat = (p - n * sd) - cp;
                    if (lat.dot(lat) <= lim2) {
                        add_mesh_contact(manifold, mesh_turn.apply(cp), sd,
                                         (tri_idx << 5U) | (p_i & 31U), mesh_turn.apply(n),
                                         deepest);
                    }
                }
            }
        } else if (top + 2 <= 32) {
            const auto left = node.first_or_left;
            if (box_overlaps_node(nodes[left], low, high)) stack[top++] = left;
            if (box_overlaps_node(nodes[left + 1], low, high)) stack[top++] = left + 1;
        }
    }
    return manifold.count > 0;
}

[[nodiscard]] inline bool mesh_touch_other(const Shape& a, const Turn& turn_a, const Shape& b,
                                           const Turn& turn_b, Hulls hulls,
                                           const MeshHeader* headers, const MeshNode* nodes,
                                           const MeshTriangle* triangles,
                                           std::uint32_t header_count, float margin,
                                           Manifold& manifold) {
    if (a.hull >= header_count) return false;
    const auto& header = headers[a.hull];
    const Real3 scale = mesh_scale(a, header);
    return b.is_round()
               ? mesh_touch_round(header, nodes, triangles, scale, turn_a, b, turn_b, margin,
                                  manifold)
               : mesh_touch_poly(header, nodes, triangles, scale, turn_a, b, turn_b, hulls, margin,
                                 manifold);
}

}  // namespace vw::physics
