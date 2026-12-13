#pragma once

#include <VWClientCore/Land/LandSnapshot.hpp>
#include <VWClientCore/Movement/IGround.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <utility>

namespace vw::client {

/// Lets players walk on the server's land. Where none has arrived, nobody can go.
class LandGround : public IGround<LandGround> {
public:
    LandGround() = default;
    explicit LandGround(LandSnapshot land) : land_(std::move(land)) {}

    [[nodiscard]] const LandSnapshot& land() const { return land_; }

private:
    friend IGround<LandGround>;

    [[nodiscard]] GroundPoint do_at(float x, float z) const;
    [[nodiscard]] float do_sea_level() const { return kSeaLevelMetres - land_.origin.local().y(); }
    [[nodiscard]] float do_water_at(float x, float z) const {
        return land_.chunks.water_at(moved_by(land_.origin, {x, 0, z})) - land_.origin.local().y();
    }

    LandSnapshot land_;
};

}  // namespace vw::client
