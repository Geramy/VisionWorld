#pragma once

#include <VWClientCore/Hud/HudSpots.hpp>
#include <VWClientCore/Waypoints/Waypoint.hpp>

namespace vw::client {

/// Where a player sees a waypoint from where they are. Angles are in radians.
struct WaypointSight {
    /// From one sign to the next one above it.
    static constexpr float kLevel = 4 * HudSpots::kDegree;

    /// `towards` leads from the player's eyes to the place, y up and -z ahead, and `metres` is
    /// the way there along the ground.
    [[nodiscard]] static WaypointSight of(const Waypoint& waypoint, const wire::Vec3& towards, float metres);

    /// How high its sign hangs: above the place, and above the faces of people who stand near.
    /// `level` counts from 0.
    [[nodiscard]] float sign_pitch(float level = 0.0F) const;

    Waypoint::Id id{};
    float metres = 0.0F;
    float reach_metres = 0.0F;
    /// To the left of straight ahead.
    float yaw = 0.0F;
    /// Upwards.
    float pitch = 0.0F;
    /// Half the width of its sign, about.
    float half_across = 0.0F;
};

}  // namespace vw::client
