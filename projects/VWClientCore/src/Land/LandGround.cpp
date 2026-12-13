#include <VWClientCore/Land/LandGround.hpp>

namespace vw::client {

float LandGround::seen(const wire::WorldPosition& place, float height) const {
    return scene_.from(at_height(place, height)).y();
}

GroundPoint LandGround::do_at(float x, float z) const {
    if (land_ == nullptr) {
        return {.is_known = false};
    }
    const auto height_at = [this](float right, float up, float back) -> std::optional<float> {
        const auto place = scene_.at({right, up, back});
        const auto height = land_->height_at(place);
        return height ? std::optional{seen(place, *height)} : std::nullopt;
    };
    const auto about = height_at(x, 0.0F, z);
    if (!about) {
        return {.is_known = false};
    }
    // Down leans a little away from the middle of the scene, and on a mountain the ground is far
    // above the sea. So the second look counts, from near the ground.
    const auto height = height_at(x, *about, z).value_or(*about);
    // Over two metres, so a walker does not feel each small triangle.
    constexpr float kReach = 1.0F;
    const auto near = [&](float right, float back) { return height_at(right, height, back).value_or(height); };
    return {.height = height,
            .rise_x = (near(x + kReach, z) - near(x - kReach, z)) / (2 * kReach),
            .rise_z = (near(x, z + kReach) - near(x, z - kReach)) / (2 * kReach)};
}

float LandGround::do_water_at(float x, float z) const {
    if (land_ == nullptr) {
        return do_sea_level();
    }
    const auto place = scene_.at({x, 0, z});
    return seen(place, land_->water_at(place));
}

}  // namespace vw::client
