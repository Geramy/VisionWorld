#pragma once

#include <VWClientCore/Movement/IGround.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Terrain/TerrainMap.hpp>

namespace vw::client {

/// Land as somebody sees it who measures from some place in the world. Where none has
/// arrived, nobody can go.
class LandGround : public IGround<LandGround> {
public:
    LandGround() = default;
    /// `land` must outlive this. Heights count from that of `origin`.
    LandGround(const TerrainMap& land, const wire::WorldPosition& origin)
        : land_(&land), origin_(origin) {}

private:
    friend IGround<LandGround>;
    [[nodiscard]] GroundPoint do_at(float x, float z) const;
    [[nodiscard]] float do_sea_level() const { return kSeaLevelMetres - height_of(origin_); }
    [[nodiscard]] float do_water_at(float x, float z) const;

    const TerrainMap* land_ = nullptr;
    wire::WorldPosition origin_{};
};

}  // namespace vw::client
