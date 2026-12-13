#include <VWClientCore/Land/LandGround.hpp>

namespace vw::client {

float LandGround::seen(const wire::WorldPosition& place, float height) const {
    return scene_.from(at_height(place, height)).y();
}

std::optional<float> LandGround::height_near(float x, float y, float z) const {
    const auto place = scene_.at({x, y, z});
    const auto height = land_->height_at(place);
    return height ? std::optional{seen(place, *height)} : std::nullopt;
}

std::optional<float> LandGround::do_height_at(float x, float z) const {
    if (land_ == nullptr) {
        return std::nullopt;
    }
    const auto about = height_near(x, 0.0F, z);
    // Down leans a little away from the middle of the scene, and on a mountain the ground is far
    // above the sea. So the second look counts, from near the ground.
    return about ? std::optional{height_near(x, *about, z).value_or(*about)} : std::nullopt;
}

GroundPoint LandGround::do_at(float x, float z) const {
    const auto known = do_height_at(x, z);
    if (!known) {
        return {.is_known = false};
    }
    const auto height = *known;
    // Over two metres, so a walker does not feel each small triangle.
    constexpr float kReach = 1.0F;
    const auto near = [&](float right, float back) { return height_near(right, height, back).value_or(height); };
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
