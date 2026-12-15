#include <VWPhysics/Shapes/MeshBvhMaker.hpp>

#include <VWPhysics/Shapes/Shape.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <vector>

namespace vw::physics {
namespace {

constexpr int kSahBins = 12;
constexpr float kMinAreaSq = 1.0e-12F;

struct Box3 {
    Real3 low{std::numeric_limits<float>::max(), std::numeric_limits<float>::max(),
              std::numeric_limits<float>::max()};
    Real3 high{-std::numeric_limits<float>::max(), -std::numeric_limits<float>::max(),
               -std::numeric_limits<float>::max()};

    void add(const Real3& p) {
        low = {std::min(low.x, p.x), std::min(low.y, p.y), std::min(low.z, p.z)};
        high = {std::max(high.x, p.x), std::max(high.y, p.y), std::max(high.z, p.z)};
    }
    void add(const Box3& other) { add(other.low); add(other.high); }
    [[nodiscard]] float area() const {
        const auto d = high - low;
        return (d.x < 0.0F || d.y < 0.0F || d.z < 0.0F)
                   ? 0.0F
                   : 2.0F * (d.x * d.y + d.y * d.z + d.z * d.x);
    }
};

struct TriBuild {
    MeshTriangle tri;
    Box3 box;
    Real3 center;
};

[[nodiscard]] float axis_of(const Real3& v, int axis) {
    return axis == 0 ? v.x : (axis == 1 ? v.y : v.z);
}

struct SahSplit {
    int axis = -1;
    float pos = 0.0F;
    float cost = std::numeric_limits<float>::max();
};

[[nodiscard]] SahSplit find_split(std::span<const TriBuild> tris, const Box3& centers,
                                  float parent_area) {
    SahSplit best;
    const auto count = static_cast<float>(tris.size());
    best.cost = count;  // leaf cost = count * 1.0
    if (parent_area <= 0.0F) {
        return best;
    }
    for (int axis = 0; axis < 3; ++axis) {
        const float lo = axis_of(centers.low, axis);
        const float hi = axis_of(centers.high, axis);
        const float span = hi - lo;
        if (span < 1.0e-6F) {
            continue;
        }
        std::array<Box3, kSahBins> bin_box{};
        std::array<std::uint32_t, kSahBins> bin_count{};
        const float inv = static_cast<float>(kSahBins) / span;
        for (const auto& t : tris) {
            const int b = std::clamp(static_cast<int>((axis_of(t.center, axis) - lo) * inv), 0,
                                     kSahBins - 1);
            bin_box[static_cast<std::size_t>(b)].add(t.box);
            ++bin_count[static_cast<std::size_t>(b)];
        }
        std::array<float, kSahBins - 1> left_area{};
        std::array<std::uint32_t, kSahBins - 1> left_count{};
        Box3 running;
        std::uint32_t seen = 0;
        for (int i = 0; i < kSahBins - 1; ++i) {
            running.add(bin_box[static_cast<std::size_t>(i)]);
            seen += bin_count[static_cast<std::size_t>(i)];
            left_area[static_cast<std::size_t>(i)] = running.area();
            left_count[static_cast<std::size_t>(i)] = seen;
        }
        running = {};
        seen = 0;
        for (int i = kSahBins - 2; i >= 0; --i) {
            running.add(bin_box[static_cast<std::size_t>(i + 1)]);
            seen += bin_count[static_cast<std::size_t>(i + 1)];
            const auto lc = left_count[static_cast<std::size_t>(i)];
            if (lc == 0 || seen == 0) {
                continue;
            }
            const float cost =
                0.5F + (left_area[static_cast<std::size_t>(i)] * static_cast<float>(lc) +
                        running.area() * static_cast<float>(seen)) /
                           parent_area;
            if (cost < best.cost) {
                best.cost = cost;
                best.axis = axis;
                best.pos = lo + (static_cast<float>(i + 1) / static_cast<float>(kSahBins)) * span;
            }
        }
    }
    return best;
}

void build_node(std::vector<TriBuild>& tris, std::uint32_t first, std::uint32_t count,
                std::uint32_t depth, std::uint32_t node_index, std::uint32_t tri_base,
                std::vector<MeshNode>& nodes) {
    Box3 bounds;
    Box3 centers;
    for (std::uint32_t i = 0; i < count; ++i) {
        bounds.add(tris[first + i].box);
        centers.add(tris[first + i].center);
    }
    auto& node = nodes[node_index];
    node.min_x = bounds.low.x;
    node.min_y = bounds.low.y;
    node.min_z = bounds.low.z;
    node.max_x = bounds.high.x;
    node.max_y = bounds.high.y;
    node.max_z = bounds.high.z;

    if (count <= MeshBvhMaker::kLeafTriangles || depth >= MeshBvhMaker::kMaxDepth) {
        node.first_or_left = tri_base + first;
        node.count = count;
        return;
    }

    const auto slice = std::span<const TriBuild>{tris.data() + first, count};
    const auto split = find_split(slice, centers, bounds.area());
    std::uint32_t mid = 0;
    if (split.axis >= 0) {
        const auto begin_it = tris.begin() + static_cast<std::ptrdiff_t>(first);
        const auto end_it = begin_it + static_cast<std::ptrdiff_t>(count);
        const auto mid_it = std::partition(begin_it, end_it, [&](const TriBuild& t) {
            return axis_of(t.center, split.axis) < split.pos;
        });
        mid = static_cast<std::uint32_t>(mid_it - begin_it);
    }
    if (mid == 0 || mid == count) {
        // Fallback: split along longest centroid axis at median.
        const auto extent = centers.high - centers.low;
        const int axis = (extent.x >= extent.y && extent.x >= extent.z)
                             ? 0
                             : (extent.y >= extent.z ? 1 : 2);
        mid = count / 2;
        const auto begin_it = tris.begin() + static_cast<std::ptrdiff_t>(first);
        std::nth_element(begin_it, begin_it + static_cast<std::ptrdiff_t>(mid),
                         begin_it + static_cast<std::ptrdiff_t>(count),
                         [&](const TriBuild& a, const TriBuild& b) {
                             return axis_of(a.center, axis) < axis_of(b.center, axis);
                         });
    }

    const auto left_index = static_cast<std::uint32_t>(nodes.size());
    nodes[node_index].first_or_left = left_index;
    nodes[node_index].count = 0;
    nodes.emplace_back();
    nodes.emplace_back();
    build_node(tris, first, mid, depth + 1, left_index, tri_base, nodes);
    build_node(tris, first + mid, count - mid, depth + 1, left_index + 1, tri_base, nodes);
}

}  // namespace

Refusal MeshBvhMaker::build(std::span<const Real3> points,
                            std::span<const std::uint32_t> indices,
                            std::vector<MeshNode>& nodes,
                            std::vector<MeshTriangle>& triangles,
                            MeshHeader& header,
                            std::span<const std::uint32_t> tri_parts) {
    if (points.empty() || indices.size() < 3 || indices.size() % 3 != 0) {
        return Refusal::BadValue;
    }
    const auto raw_tris = indices.size() / 3;
    if (raw_tris > kMaxTriangles) {
        return Refusal::TooLarge;
    }
    Box3 raw_box;
    for (const auto& p : points) {
        if (!std::isfinite(p.x + p.y + p.z)) {
            return Refusal::BadValue;
        }
        raw_box.add(p);
    }
    const Real3 middle = (raw_box.low + raw_box.high) * 0.5F;
    const Real3 half = (raw_box.high - raw_box.low) * 0.5F;
    const Real3 safe_half{std::max(half.x, Shape::kSmallest), std::max(half.y, Shape::kSmallest),
                          std::max(half.z, Shape::kSmallest)};

    std::vector<TriBuild> work;
    work.reserve(raw_tris);
    float max_r2 = 0.0F;
    for (std::size_t i = 0; i < raw_tris; ++i) {
        const auto i0 = indices[i * 3], i1 = indices[i * 3 + 1], i2 = indices[i * 3 + 2];
        if (i0 >= points.size() || i1 >= points.size() || i2 >= points.size()) return Refusal::BadValue;
        const Real3 a = points[i0] - middle, b = points[i1] - middle, c = points[i2] - middle;
        const Real3 e1 = b - a, e2 = c - a, n = e1.cross(e2);
        const float n2 = n.dot(n);
        if (n2 < kMinAreaSq) continue;
        const std::uint32_t part_id = i < tri_parts.size() ? tri_parts[i] : 0U;
        TriBuild tb{{a, 0.0F, e1, 0.0F, e2, 0.0F, n * (1.0F / std::sqrt(n2)), part_id}, {}, (a + b + c) * (1.0F / 3.0F)};
        tb.box.add(a); tb.box.add(b); tb.box.add(c);
        work.push_back(tb);
        max_r2 = std::max(max_r2, std::max(a.dot(a), std::max(b.dot(b), c.dot(c))));
    }
    if (work.empty()) {
        return Refusal::BadValue;
    }

    const auto node_offset = static_cast<std::uint32_t>(nodes.size());
    const auto tri_offset = static_cast<std::uint32_t>(triangles.size());
    nodes.reserve(nodes.size() + work.size() * 2);
    nodes.emplace_back();
    build_node(work, 0, static_cast<std::uint32_t>(work.size()), 0, node_offset, tri_offset,
               nodes);
    triangles.reserve(triangles.size() + work.size());
    for (const auto& tb : work) {
        triangles.push_back(tb.tri);
    }

    header = {node_offset,
              static_cast<std::uint32_t>(nodes.size()) - node_offset,
              tri_offset,
              static_cast<std::uint32_t>(work.size()),
              safe_half,
              std::sqrt(max_r2),
              middle,
              8.0F * safe_half.x * safe_half.y * safe_half.z,
              static_cast<std::uint32_t>(points.size()),
              {}};
    return Refusal::None;
}

}  // namespace vw::physics
