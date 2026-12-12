#pragma once

#include <VWClient/Render/ShaderTypes.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::client {

/// The triangles on the surface of FigureShape. It finds the cells of a grid that
/// the surface passes through, puts one vertex in each and joins neighbours.
class FigureMesh {
public:
    static constexpr float kCellMetres = 0.02F;

    FigureMesh();

    [[nodiscard]] const std::vector<VWFigureVertex>& vertices() const { return vertices_; }
    [[nodiscard]] const std::vector<std::uint32_t>& indices() const { return indices_; }

private:
    using Cell = std::array<std::uint32_t, 3>;
    static constexpr std::uint32_t kNoVertex = ~0U;

    void measure_corners();
    void add_vertex(const Cell& cell);
    void add_faces(const Cell& cell);

    [[nodiscard]] std::size_t index_of(const Cell& cell) const;
    [[nodiscard]] static simd_float3 position_of(const Cell& cell);

    /// Grid corners along x, y and z.
    Cell size_;
    std::vector<float> distances_;
    std::vector<std::uint32_t> vertex_in_cell_;
    std::vector<VWFigureVertex> vertices_;
    std::vector<std::uint32_t> indices_;
};

}  // namespace vw::client
