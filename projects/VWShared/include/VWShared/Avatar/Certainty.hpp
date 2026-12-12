#pragma once

#include <cstdint>

namespace vw::avatar {

/// How well a part of a pose is known. More certain sources replace less certain ones.
enum class Certainty : std::uint8_t {
    /// Nobody said anything: the rest pose.
    Rest,
    /// Worked out from something else, such as an elbow from a hand.
    Estimated,
    /// Measured by a camera or a sensor.
    Tracked,
};

}  // namespace vw::avatar
