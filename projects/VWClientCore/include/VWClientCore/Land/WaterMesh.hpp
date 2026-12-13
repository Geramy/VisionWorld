#pragma once

#include <VWClientCore/Land/FarMesh.hpp>
#include <VWShared/Terrain/OverviewTile.hpp>
#include <VWShared/Terrain/TerrainChunk.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::client {

/// A place on the surface of the water, in cells of average size from the corner of its land,
/// each counted as its metres.
struct WaterPoint {
    float x;
    float height;
    float z;
};

/// The surface of rivers and lakes, without what lies under the ground or in the sea.
class WaterMesh {
public:
    explicit WaterMesh(const TerrainChunk& chunk);
    /// Cut into the blocks of FarMesh.
    explicit WaterMesh(const OverviewTile& tile);

    /// Three for each triangle, all of one block together.
    [[nodiscard]] const std::vector<WaterPoint>& points() const { return points_; }
    /// Where the points of each block of a tile begin, and where the last ones end.
    [[nodiscard]] const std::array<std::uint32_t, FarMesh::kBlocks + 1>& starts() const {
        return starts_;
    }

private:
    /// A cell of the water and how the land under it is measured.
    struct Scale {
        float metres;
        float metres_per_unit;
        std::size_t land_cells;
    };

    template <typename Land>
    void add_cell(const Land& land, const Scale& scale, std::size_t x, std::size_t z);

    std::vector<WaterPoint> points_;
    std::array<std::uint32_t, FarMesh::kBlocks + 1> starts_{};
};

}  // namespace vw::client
