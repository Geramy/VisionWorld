#pragma once

#include <VWSchemas/common/Space_generated.h>

#include <compare>
#include <cstdint>
#include <string>

namespace vw::client {

enum class WaypointKind : std::uint8_t {
    /// Land of the player.
    Land,
    /// A city of the player.
    City,
    /// Land of a group they are in.
    Group,
    Friend,
    /// Where everyone begins.
    Start,
    /// A place they marked on the map.
    Marked,
};

/// A place in the world that a sign in the view can point to.
struct Waypoint {
    struct Id {
        [[nodiscard]] auto operator<=>(const Id&) const = default;

        WaypointKind kind{};
        /// The area or the person. 0 for kinds with one place only.
        std::uint64_t number = 0;
    };

    Id id{};
    std::string name{};
    /// Of a place that is known only as somewhere in this city.
    std::string city{};
    wire::WorldPosition place{};
    /// Whoever is nearer has arrived, and needs no sign. 0 for what is left out on arrival.
    float reach_metres = 0.0F;
};

}  // namespace vw::client
