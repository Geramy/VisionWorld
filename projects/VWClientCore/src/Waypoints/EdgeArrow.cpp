#include <VWClientCore/Waypoints/EdgeArrow.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

constexpr float kHalfTurn = std::numbers::pi_v<float>;
/// Beyond these angles a goal is out of view, and it is back once it is clearly inside.
constexpr float kSeenSide = 28 * HudSpots::kDegree;
constexpr float kSeenUpwards = 20 * HudSpots::kDegree;
constexpr float kClearlyInside = 4 * HudSpots::kDegree;
/// This near to straight behind, the arrow stays on its side, as both ways are as long.
constexpr float kBehind = 15 * HudSpots::kDegree;

}  // namespace

std::optional<EdgeArrow::Look> EdgeArrow::update(float yaw, float pitch) {
    yaw = std::remainder(yaw, 2.0F * kHalfTurn);
    const auto inside = is_left_ ? kClearlyInside : 0.0F;
    if (std::abs(yaw) < kSeenSide - inside && std::abs(pitch) < kSeenUpwards - inside) {
        is_left_.reset();
        return std::nullopt;
    }
    const bool is_behind = std::abs(yaw) > kHalfTurn - kBehind;
    const bool is_left = is_left_ && is_behind ? *is_left_ : yaw > 0.0F;
    is_left_ = is_left;

    const auto left = is_left == (yaw > 0.0F) ? yaw : yaw + (is_left ? 2.0F : -2.0F) * kHalfTurn;
    Look look{.yaw = std::clamp(left, -kSide, kSide), .pitch = std::clamp(pitch, kBottom, kTop)};
    look.turn = std::atan2(pitch - look.pitch, look.yaw - left);
    return look;
}

}  // namespace vw::client
