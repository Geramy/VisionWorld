#pragma once

#include <VWClientCore/Movement/IGround.hpp>
#include <VWClientCore/World/Scene.hpp>
#include <VWShared/Terrain/TerrainMap.hpp>

namespace vw::client {

/// Land in a scene. Where none has arrived, nobody can go.
class LandGround : public IGround<LandGround> {
public:
    LandGround() = default;
    /// `land` must outlive this.
    LandGround(const TerrainMap& land, const Scene& scene) : land_(&land), scene_(scene) {}

private:
    friend IGround<LandGround>;
    [[nodiscard]] GroundPoint do_at(float x, float z) const;
    [[nodiscard]] float do_sea_level() const { return kSeaLevelMetres; }
    [[nodiscard]] float do_water_at(float x, float z) const;
    /// What lies so many metres above height 0 at a place, as a height in the scene.
    [[nodiscard]] float seen(const wire::WorldPosition& place, float height) const;

    const TerrainMap* land_ = nullptr;
    Scene scene_;
};

}  // namespace vw::client
