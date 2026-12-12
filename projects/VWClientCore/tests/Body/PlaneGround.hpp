#pragma once

#include <VWClientCore/Movement/IGround.hpp>

namespace vw::client {

/// Climbs evenly, by so many metres for each metre towards x and z.
class PlaneGround : public IGround<PlaneGround> {
public:
    PlaneGround(float rise_x, float rise_z) : rise_x_(rise_x), rise_z_(rise_z) {}

private:
    friend IGround<PlaneGround>;

    [[nodiscard]] GroundPoint do_at(float x, float z) const {
        return {x * rise_x_ + z * rise_z_, rise_x_, rise_z_};
    }
    [[nodiscard]] float do_sea_level() const { return -100.0F; }

    float rise_x_;
    float rise_z_;
};

}  // namespace vw::client
