#pragma once

namespace vw::client {

/// Where the player stands, in their own room or in the world. x and z are metres
/// from where they began; yaw 0 faces -z.
struct PlayerStance {
    float x = 0.0F;
    float z = 0.0F;
    float yaw = 0.0F;
    /// How far a jump has the feet above the ground.
    float metres_up = 0.0F;
};

}  // namespace vw::client
