#include <VWClientCore/Waypoints/WaypointStand.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

/// Both eyes see the same of what is further away.
constexpr float kFurthest = 100.0F;
/// Nothing hangs right before the eyes.
constexpr float kNearest = 2.0F;

wire::Vec3 along(float yaw, float pitch, float metres) {
    const auto level = std::cos(pitch) * metres;
    return {-std::sin(yaw) * level, std::sin(pitch) * metres, -std::cos(yaw) * level};
}

}  // namespace

WaypointStand WaypointStand::of(const wire::Vec3& towards, float level) {
    const auto sight = WaypointSight::of({}, towards, 0.0F);
    const auto metres = std::clamp(length(towards), kNearest, kFurthest);
    return {.sign = along(sight.yaw, sight.sign_pitch(level), metres),
            .foot = along(sight.yaw, sight.pitch, metres),
            .metres = metres};
}

}  // namespace vw::client
