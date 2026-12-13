#pragma once

#include <VWClientCore/Waypoints/HiddenWaypoints.hpp>

namespace vw::client {

/// Which signs to places the player wants to see. The app remembers it.
class WaypointSettings {
public:
    /// "-ShowWaypoints NO" at launch hides all.
    [[nodiscard]] static bool are_shown();
    static void set_shown(bool are_shown);

    /// Whether the player wants this kind while they are shown. "-WaypointsToFriends NO" and
    /// the like at launch leave one out.
    [[nodiscard]] static bool includes(WaypointKind kind);

    /// Single places that they do not want to see.
    [[nodiscard]] static HiddenWaypoints hidden();
    static void hide(const Waypoint::Id& id);
};

}  // namespace vw::client
