#pragma once

namespace vw::client {

/// Where a head is in the player's room, in metres, and which way it faces, in
/// radians. Yaw 0 faces -z and grows to the left; pitch grows upwards.
struct HeadPose {
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;
    float yaw = 0.0F;
    float pitch = 0.0F;
};

}  // namespace vw::client
