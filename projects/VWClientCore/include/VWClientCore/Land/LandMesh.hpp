#pragma once

#include <VWShared/Terrain/TerrainMap.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::client {

/// One point of drawn land. Its place follows from its number; see LandMesh.
struct LandVertex {
    float height = 0.0F;
    /// Metres it climbs for each metre towards +x and +z, for the light.
    float rise_x = 0.0F;
    float rise_z = 0.0F;
};

/// How chunks are drawn. Points come straight from the chunk's samples, and cells
/// are cut like TerrainChunk::height_at() cuts them, so feet touch what eyes see.
/// All chunks share the lists of triangles, one list for each level of detail.
class LandMesh {
public:
    /// Cells of 1, 2 and 4 metres.
    static constexpr std::size_t kLevels = 3;
    static constexpr std::size_t kPointsPerSide = TerrainChunk::kSamplesPerSide;
    static constexpr std::size_t kGridPoints = TerrainChunk::kSampleCount;
    /// Below each edge hangs a skirt. It closes the cracks between neighbours with
    /// different cells.
    static constexpr std::size_t kPoints = kGridPoints + 4 * kPointsPerSide;

    /// In metres from the chunk's corner.
    struct Place {
        std::size_t x;
        std::size_t z;
    };

    /// Where a point is: row after row from the lowest z, then the skirts at the
    /// lowest z, the highest z, the lowest x and the highest x. Terrain.metal does
    /// the same.
    [[nodiscard]] static Place place_of(std::size_t point);

    /// The points of `chunk`. `land` is asked about its neighbours, so the light
    /// changes evenly across their edges.
    [[nodiscard]] static std::vector<LandVertex> points(const TerrainChunk& chunk,
                                                        const TerrainMap& land);

    /// Three points for each triangle.
    [[nodiscard]] static std::vector<std::uint32_t> triangles(std::size_t level);
};

}  // namespace vw::client
