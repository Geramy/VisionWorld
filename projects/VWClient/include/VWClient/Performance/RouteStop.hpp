#pragma once

#include <array>
#include <cstddef>

namespace vw::client {

/// One view on a fixed way through the built-in land. Its pictures never change unless the
/// way we draw does, so times of different versions and machines can be compared. Do not
/// change the stops: add new ones, or all earlier numbers lose their meaning.
struct RouteStop {
    /// All show the same hills. The server sends them in patches with a point for every metre,
    /// and land as far as 11 km, where else there would be sky.
    enum class Land { BuiltIn, Server, ServerAndFar };

    const char* name;
    /// Metres from where the player starts.
    float x;
    float z;
    /// Degrees to the left of north, and up.
    float yaw;
    float pitch;
    /// In front of the player, as many as a full group and a full view.
    std::size_t people;
    /// Walking darkens the edges of the view.
    bool is_walking;
    /// Names above the people, the small map, a sign and the ring of a long pinch.
    bool has_hud = false;
    bool has_large_map = false;
    /// 1 hides the world, as in the middle of a journey.
    float darkness = 0.0F;
    Land land = Land::BuiltIn;
    /// All land as far as one sees has as much built on it as it may.
    bool is_built_up = false;
    /// Instead of `people`: one person this far away, who looks at the player. 0 for nobody.
    float face_metres = 0.0F;
    /// As many signs of waypoints as there may be.
    bool has_waypoints = false;
};

inline constexpr std::array kRoute{
    RouteStop{"open land", 0, 0, 180, -8, 20, true},
    RouteStop{"mountains", 0, 0, 0, -8, 20, true},
    RouteStop{"crowd", 0, 0, 0, -8, 100, true},
    RouteStop{"water", 60, 0, -90, -8, 20, true},
    RouteStop{"sky", 0, 0, 0, 25, 0, false},
    RouteStop{"feet", 0, 0, 20, -45, 0, true},
    RouteStop{"rock", -65, -253, 0, 0, 0, true},
    RouteStop{"full view", 0, 0, 0, -8, 256, true},
    RouteStop{.name = "hud", .x = 0, .z = 0, .yaw = 180, .pitch = -8, .people = 100, .is_walking = true, .has_hud = true},
    RouteStop{.name = "large map", .x = 0, .z = 0, .yaw = 180, .pitch = -8, .people = 20, .is_walking = true,
              .has_hud = true, .has_large_map = true},
    RouteStop{.name = "journey", .x = 0, .z = 0, .yaw = 180, .pitch = -8, .people = 20, .is_walking = true,
              .darkness = 1.0F},
    RouteStop{.name = "server land", .x = 0, .z = 0, .yaw = 180, .pitch = -8, .people = 20, .is_walking = true,
              .land = RouteStop::Land::Server},
    RouteStop{.name = "server hills", .x = 0, .z = 0, .yaw = 0, .pitch = -8, .people = 20, .is_walking = true,
              .land = RouteStop::Land::Server},
    RouteStop{.name = "far land", .x = 0, .z = 0, .yaw = 180, .pitch = -8, .people = 20, .is_walking = true,
              .land = RouteStop::Land::ServerAndFar},
    RouteStop{.name = "far hills", .x = 0, .z = 0, .yaw = 0, .pitch = -8, .people = 20, .is_walking = true,
              .land = RouteStop::Land::ServerAndFar},
    RouteStop{.name = "town", .x = 0, .z = 0, .yaw = 180, .pitch = -8, .people = 20, .is_walking = true,
              .is_built_up = true},
    RouteStop{.name = "server feet", .x = 0, .z = 0, .yaw = 20, .pitch = -45, .people = 0, .is_walking = false,
              .land = RouteStop::Land::Server},
    RouteStop{.name = "server rock", .x = -65, .z = -253, .yaw = 0, .pitch = 0, .people = 0, .is_walking = false,
              .land = RouteStop::Land::Server},
    RouteStop{.name = "server shore", .x = 60, .z = 0, .yaw = -90, .pitch = -15, .people = 0, .is_walking = false,
              .land = RouteStop::Land::Server},
    RouteStop{.name = "face", .x = 0, .z = 0, .yaw = 0, .pitch = 0, .people = 0, .is_walking = false,
              .face_metres = 0.45F},
    RouteStop{.name = "waypoints", .x = 0, .z = 0, .yaw = 0, .pitch = -8, .people = 20, .is_walking = true,
              .has_waypoints = true},
};

}  // namespace vw::client
