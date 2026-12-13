#pragma once

#include <VWClient/Sign/SignPicture.hpp>
#include <VWClientCore/Waypoints/EdgeArrow.hpp>
#include <VWClientCore/Waypoints/WaypointStand.hpp>

#include <memory>
#include <optional>

namespace vw::client {

/// The sign of a waypoint, as it is in a frame.
struct ShownWaypoint {
    /// Of each place in the picture, from top to bottom.
    static constexpr float kLinePoints = 64.0F;
    static constexpr float kPixelsPerPoint = 3.0F;

    std::shared_ptr<const SignPicture> picture;
    WaypointStand stand;
    /// Its place in the view instead, for a goal that is out of sight.
    std::optional<EdgeArrow::Look> at_edge;
    float opacity = 1.0F;
    /// Where the player wants to go.
    bool is_goal = false;
    /// Whether land hides the place.
    bool is_behind_land = false;
};

}  // namespace vw::client
