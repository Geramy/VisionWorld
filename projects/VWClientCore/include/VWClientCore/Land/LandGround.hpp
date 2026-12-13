#pragma once

#include <VWClientCore/Land/LandArea.hpp>
#include <VWClientCore/Movement/IGround.hpp>
#include <VWClientCore/World/Scene.hpp>
#include <VWShared/Terrain/TerrainMap.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace vw::client {

/// Land in a scene. Where none has arrived, nobody can go.
class LandGround : public IGround<LandGround> {
public:
    LandGround() = default;
    /// `land` must outlive this.
    LandGround(const TerrainMap& land, const Scene& scene) : land_(&land), scene_(scene) {}

    /// For whoever asks often: from now on it keeps what it finds out about the areas in which
    /// it is asked. Then the land must stay as it is, and only one thread may ask.
    void keep_areas() { areas_.assign(std::size_t{kAreas} * kAreas, {}); }

private:
    friend IGround<LandGround>;
    [[nodiscard]] GroundPoint do_at(float x, float z) const;
    [[nodiscard]] std::optional<float> do_height_at(float x, float z) const;
    [[nodiscard]] float do_sea_level() const { return kSeaLevelMetres; }
    [[nodiscard]] float do_water_at(float x, float z) const;
    /// A power of two, along each axis. Areas that far apart take each other's place.
    static constexpr std::int32_t kAreas = 16;

    /// Null when it keeps none.
    [[nodiscard]] const LandArea* area_at(float x, float z) const;
    /// The height of the land at a place that is given in the scene.
    [[nodiscard]] std::optional<float> height_near(float x, float y, float z) const;
    /// What lies so many metres above height 0 at a place, as a height in the scene.
    [[nodiscard]] float seen(const wire::WorldPosition& place, float height) const;

    const TerrainMap* land_ = nullptr;
    Scene scene_;
    mutable std::vector<LandArea> areas_;
};

}  // namespace vw::client
