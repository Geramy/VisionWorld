#pragma once

#include <VWClientCore/View/RoundTarget.hpp>
#include <VWClientCore/Waypoints/Waypoint.hpp>

namespace vw::client {

/// A waypoint whose sign the player pinched, to see what they can do there.
struct HeldWaypoint {
    Waypoint waypoint;
    /// Where they saw it, in their room.
    RoundTarget spot;
    /// Whether they are on their way there.
    bool is_goal = false;
};

}  // namespace vw::client
