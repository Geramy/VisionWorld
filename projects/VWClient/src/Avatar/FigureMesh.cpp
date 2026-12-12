#include <VWClient/Avatar/FigureMesh.hpp>

#include <VWClient/Avatar/FigureShape.hpp>

#include <utility>

namespace vw::client {
namespace {

std::uint32_t corners_between(float lowest, float highest, float cell_metres) {
    return static_cast<std::uint32_t>((highest - lowest) / cell_metres) + 2;
}

simd_float3 normal_at(simd_float3 point) {
    constexpr float kStep = 0.004F;
    const auto slope = [&](simd_float3 step) {
        return FigureShape::distance_to(point + step) - FigureShape::distance_to(point - step);
    };
    return simd_normalize(simd_float3{slope(simd_float3{kStep, 0, 0}),
                                      slope(simd_float3{0, kStep, 0}),
                                      slope(simd_float3{0, 0, kStep})});
}

template <typename Visit>
void for_each_cell(const std::array<std::uint32_t, 3>& size, Visit visit) {
    for (std::uint32_t z = 0; z < size[2]; ++z) {
        for (std::uint32_t y = 0; y < size[1]; ++y) {
            for (std::uint32_t x = 0; x < size[0]; ++x) {
                visit(std::array{x, y, z});
            }
        }
    }
}

}  // namespace

FigureMesh::FigureMesh(float cell_metres)
    : cell_metres_(cell_metres),
      size_{corners_between(FigureShape::kLowest.x, FigureShape::kHighest.x, cell_metres),
            corners_between(FigureShape::kLowest.y, FigureShape::kHighest.y, cell_metres),
            corners_between(FigureShape::kLowest.z, FigureShape::kHighest.z, cell_metres)} {
    measure_corners();
    const Cell cells{size_[0] - 1, size_[1] - 1, size_[2] - 1};
    for_each_cell(cells, [&](const Cell& cell) { add_vertex(cell); });
    for_each_cell(cells, [&](const Cell& cell) { add_faces(cell); });
    distances_ = {};
    vertex_in_cell_ = {};
}

void FigureMesh::measure_corners() {
    const auto count = std::size_t{size_[0]} * size_[1] * size_[2];
    distances_.resize(count);
    vertex_in_cell_.assign(count, kNoVertex);
    for_each_cell(size_, [&](const Cell& corner) {
        distances_[index_of(corner)] = FigureShape::distance_to(position_of(corner));
    });
}

void FigureMesh::add_vertex(const Cell& cell) {
    unsigned inside = 0;
    for (std::uint32_t corner = 0; corner < 8; ++corner) {
        const Cell at{cell[0] + (corner & 1), cell[1] + (corner >> 1 & 1), cell[2] + (corner >> 2)};
        inside += distances_[index_of(at)] < 0.0F ? 1 : 0;
    }
    if (inside == 0 || inside == 8) {
        return;
    }

    // Walk from the middle of the cell to the surface.
    auto point = position_of(cell) + cell_metres_ / 2;
    for (int step = 0; step < 3; ++step) {
        point -= normal_at(point) * FigureShape::distance_to(point);
    }
    vertex_in_cell_[index_of(cell)] = static_cast<std::uint32_t>(vertices_.size());
    vertices_.push_back({point, normal_at(point), FigureShape::leg_at(point),
                         FigureShape::arm_at(point)});
}

/// Where the surface crosses a grid edge, the four cells around that edge share a
/// face.
void FigureMesh::add_faces(const Cell& cell) {
    const bool starts_inside = distances_[index_of(cell)] < 0.0F;
    for (std::size_t axis = 0; axis < 3; ++axis) {
        const auto second = (axis + 1) % 3;
        const auto third = (axis + 2) % 3;
        auto end = cell;
        ++end[axis];
        if (cell[second] == 0 || cell[third] == 0 ||
            starts_inside == (distances_[index_of(end)] < 0.0F)) {
            continue;
        }

        std::array<Cell, 4> around{cell, cell, cell, cell};
        --around[1][second];
        --around[2][second];
        --around[2][third];
        --around[3][third];
        if (!starts_inside) {
            std::swap(around[1], around[3]);
        }
        for (const auto corner : {0U, 1U, 2U, 0U, 2U, 3U}) {
            indices_.push_back(vertex_in_cell_[index_of(around[corner])]);
        }
    }
}

std::size_t FigureMesh::index_of(const Cell& cell) const {
    return (std::size_t{cell[2]} * size_[1] + cell[1]) * size_[0] + cell[0];
}

simd_float3 FigureMesh::position_of(const Cell& cell) const {
    return FigureShape::kLowest + simd_float3{static_cast<float>(cell[0]),
                                              static_cast<float>(cell[1]),
                                              static_cast<float>(cell[2])} *
                                      cell_metres_;
}

}  // namespace vw::client
