#pragma once

#include <VWClientCore/Land/LandMesh.hpp>

#include <cstddef>

namespace vw::client {

/// How finely to draw a chunk, depending on how far away it begins.
class LandDetail {
public:
    /// Closer than this, people are seen standing exactly on the drawn land.
    static constexpr double kFinestUpToMetres = 48.0;
    static constexpr double kMiddleUpToMetres = 160.0;

    /// For LandMesh::triangles(). `metres` is how far away the chunk begins.
    [[nodiscard]] static std::size_t level_at(double metres) {
        if (metres <= kFinestUpToMetres) {
            return 0;
        }
        return metres <= kMiddleUpToMetres ? 1 : LandMesh::kLevels - 1;
    }
};

}  // namespace vw::client
