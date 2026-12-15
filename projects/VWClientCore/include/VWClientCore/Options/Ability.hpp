#pragma once

#include <cstdint>

namespace vw::client {

/// What can be done with a thing in the world. One thing may have several. This is a
/// fixed set that the server knows too, never something that comes with an object.
enum class Ability : std::uint8_t {
    /// Ground that can be stood on.
    Ground,
    Person,
    /// A place that someone looks at on one of the maps.
    Map,
    /// Something that a person built.
    Thing,
    /// The sign of a place that may be far away.
    Waypoint,
    Companion,
};

}  // namespace vw::client
