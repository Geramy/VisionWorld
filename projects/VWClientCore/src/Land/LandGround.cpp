#include <VWClientCore/Land/LandGround.hpp>

#include <VWShared/Core/WorldPosition.hpp>

namespace vw::client {

GroundPoint LandGround::do_at(float x, float z) const {
    if (land_ == nullptr) {
        return {.is_known = false};
    }
    const auto height_at = [this](float east, float south) {
        return land_->height_at(moved_by(origin_, {east, 0, south}));
    };
    const auto height = height_at(x, z);
    if (!height) {
        return {.is_known = false};
    }
    // Over two metres, so a walker does not feel each small triangle.
    constexpr float kReach = 1.0F;
    const auto near = [&](float east, float south) { return height_at(east, south).value_or(*height); };
    return {.height = *height - origin_.local().y(),
            .rise_x = (near(x + kReach, z) - near(x - kReach, z)) / (2 * kReach),
            .rise_z = (near(x, z + kReach) - near(x, z - kReach)) / (2 * kReach)};
}

float LandGround::do_water_at(float x, float z) const {
    return land_ == nullptr ? do_sea_level()
                            : land_->water_at(moved_by(origin_, {x, 0, z})) - origin_.local().y();
}

}  // namespace vw::client
