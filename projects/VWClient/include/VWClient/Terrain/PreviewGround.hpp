#pragma once

#include <VWClient/Terrain/PreviewTerrain.hpp>
#include <VWClientCore/Movement/IGround.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {

/// Lets players walk on the made-up landscape, exactly where it is drawn.
class PreviewGround : public IGround<PreviewGround> {
public:
    PreviewGround() = default;

private:
    friend IGround<PreviewGround>;

    [[nodiscard]] GroundPoint do_at(float x, float z) const {
        constexpr float kEdgeMetres = PreviewTerrain::kSizeMetres / 2;
        if (std::max(std::abs(x), std::abs(z)) >= kEdgeMetres) {
            // Nothing is drawn out there. Deep water is what walkers avoid.
            return {.height = -1000.0F};
        }
        const auto surface = PreviewTerrain::surface_at(x, z);
        return {surface.position.y, -surface.normal.x / surface.normal.y,
                -surface.normal.z / surface.normal.y};
    }
    [[nodiscard]] float do_sea_level() const { return PreviewTerrain::kSeaLevel; }
};

}  // namespace vw::client
