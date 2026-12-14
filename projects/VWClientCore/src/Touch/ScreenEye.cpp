#include <VWClientCore/Movement/StickControls.hpp>
#include <VWClientCore/Touch/ScreenEye.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {

void ScreenEye::drag(float right, float down) {
    const auto radians = kDragGain / points_per_unit();
    yaw_ = std::remainder(yaw_ + right * radians, 2.0F * std::numbers::pi_v<float>);
    pitch_ = std::clamp(pitch_ + down * radians, -kSteepest, kSteepest);
}

void ScreenEye::turn_with_stick(float right, float up, float seconds, float speed) {
    constexpr float kPointsPerSecond = 900.0F;
    const auto turn = [&](float push) {
        return std::abs(push) > StickControls::kStill ? -push * kPointsPerSecond * seconds * speed : 0.0F;
    };
    drag(turn(right), -turn(up));
}

Ray ScreenEye::through(const ScreenSpot& spot) const {
    const auto unit = points_per_unit();
    const auto right = (spot.x - screen_.width / 2.0F) / unit;
    const auto up = (screen_.height / 2.0F - spot.y) / unit;
    // Nods first and then turns, like a head.
    const auto ahead = std::cos(pitch_) - up * std::sin(pitch_);
    const auto rise = std::sin(pitch_) + up * std::cos(pitch_);
    const auto x = right * std::cos(yaw_) - ahead * std::sin(yaw_);
    const auto z = -right * std::sin(yaw_) - ahead * std::cos(yaw_);
    const auto length = std::hypot(x, rise, z);
    return {{0.0F, height_, 0.0F}, {x / length, rise / length, z / length}};
}

float ScreenEye::points_per_unit() const {
    static const auto half = std::tan(kShortSideDegrees / 2.0F * std::numbers::pi_v<float> / 180.0F);
    return std::min(screen_.width, screen_.height) / 2.0F / half;
}

}  // namespace vw::client
