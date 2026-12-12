#pragma once

#include <VWClientCore/Land/LandMesh.hpp>

#include <cstddef>

namespace vw::client {

/// How finely to draw a chunk, depending on how far away it begins.
class LandDetail {
public:
    /// Closer than this, people are seen standing exactly on the drawn land.
    static constexpr float kFinestUpToMetres = 48.0F;
    static constexpr float kMiddleUpToMetres = 160.0F;

    /// `x` and `z` are metres from the chunk's corner to the viewer.
    [[nodiscard]] static float distance_to_chunk(float x, float z);

    /// For LandMesh::triangles().
    [[nodiscard]] static std::size_t level_at(float metres) {
        if (metres <= kFinestUpToMetres) {
            return 0;
        }
        return metres <= kMiddleUpToMetres ? 1 : LandMesh::kLevels - 1;
    }
};

}  // namespace vw::client
