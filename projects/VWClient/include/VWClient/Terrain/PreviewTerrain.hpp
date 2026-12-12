#pragma once

#include <cstdint>
#include <vector>

#include <VWClient/Render/ShaderTypes.h>

namespace vw::client {

/// A made-up landscape to stand in until the server sends real land.
class PreviewTerrain {
public:
    static constexpr float kSizeMetres = 1024.0F;
    static constexpr std::uint32_t kCellsPerSide = 256;
    static constexpr float kSeaLevel = -18.0F;

    PreviewTerrain();

    /// Metres above the place where the player stands, which is the centre.
    [[nodiscard]] static float height_at(float x, float z);

    /// The drawn surface at a place. Between the corners of a triangle it differs
    /// from height_at(), and feet must not sink into what people see.
    [[nodiscard]] static VWTerrainVertex surface_at(float x, float z);

    [[nodiscard]] const std::vector<VWTerrainVertex>& vertices() const { return vertices_; }
    [[nodiscard]] const std::vector<std::uint32_t>& indices() const { return indices_; }

private:
    void add_vertices();
    void add_indices();

    std::vector<VWTerrainVertex> vertices_;
    std::vector<std::uint32_t> indices_;
};

}  // namespace vw::client
