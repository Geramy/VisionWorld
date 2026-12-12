#include <VWClientCore/Land/LandGround.hpp>

#include <VWShared/Core/WorldPosition.hpp>

namespace vw::client {

GroundPoint LandGround::do_at(float x, float z) const {
    const auto height_at = [this](float east, float south) {
        return land_.chunks.height_at(moved_by(land_.origin, {east, 0, south}));
    };
    const auto height = height_at(x, z);
    if (!height) {
        return {.is_known = false};
    }
    // Over two metres, so a walker does not feel each small triangle.
    constexpr float kReach = 1.0F;
    const auto near = [&](float east, float south) { return height_at(east, south).value_or(*height); };
    return {.height = *height - land_.origin.local().y(),
            .rise_x = (near(x + kReach, z) - near(x - kReach, z)) / (2 * kReach),
            .rise_z = (near(x, z + kReach) - near(x, z - kReach)) / (2 * kReach)};
}

}  // namespace vw::client
