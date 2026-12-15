#pragma once

#include <cmath>
#include <string_view>

namespace vw::client {

/// Classifies a scene offset using the player's horizontal facing, independent of head pitch.
[[nodiscard]] inline std::string_view direction_from_player(float x, float z, float yaw) {
    const auto east = std::sin(yaw);
    const auto north = std::cos(yaw);
    const auto ahead = -x * east - z * north;
    const auto left = -x * north + z * east;
    return std::abs(ahead) >= std::abs(left) ? (ahead >= 0 ? "ahead of" : "behind")
                                          : (left >= 0 ? "to the left of" : "to the right of");
}

}  // namespace vw::client
