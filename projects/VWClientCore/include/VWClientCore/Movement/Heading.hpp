#pragma once

namespace vw::client {

/// A direction in the player's room, with y up.
struct Direction {
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;
};

/// Which way a head faces on the map.
class Heading {
public:
    /// As a yaw: 0 is towards -z, and it grows to the left. Looking up or down or
    /// tilting the head does not change it.
    [[nodiscard]] static float of(const Direction& forward, const Direction& up);
};

}  // namespace vw::client
