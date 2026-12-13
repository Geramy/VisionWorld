#pragma once

#include <VWClientCore/Hud/HudSpots.hpp>
#include <VWClientCore/Waypoints/WaypointSight.hpp>

namespace vw::client {

/// Where the sign of a waypoint is drawn, in metres from the player's eyes, y up. Far ones come
/// nearer along the line of sight, which nobody can tell from there.
struct WaypointStand {
    /// Half the height of one line on a sign, in radians, however far the place is.
    static constexpr float kHalfLine = 1.7F * HudSpots::kDegree;
    /// How much larger the sign of a goal is.
    static constexpr float kGoal = 1.25F;

    /// See WaypointSight::sign_pitch for `level`.
    [[nodiscard]] static WaypointStand of(const wire::Vec3& towards, float level = 0.0F);

    /// The middle of the sign.
    wire::Vec3 sign;
    /// Below it, where the place is.
    wire::Vec3 foot;
    /// From the eyes to the sign.
    float metres = 0.0F;
};

}  // namespace vw::client
