#pragma once

#include <VWClientCore/Jump/JumpInput.hpp>

namespace vw::client {

/// What the player asks for in one frame, whichever device they use.
struct WalkInput {
    /// How far they push to the right and forwards of where their head faces. Both
    /// together are at most 1 long, which means the full walking speed.
    float right = 0.0F;
    float forward = 0.0F;
    /// How far beyond walking they go that way, from 0 to 1, which means a full run.
    float run = 0.0F;
    /// Radians per second to turn to the right. Negative turns left.
    float yaw_speed_right = 0.0F;
    /// They walk to some place, so their way does not turn with their head.
    bool keeps_way = false;
    /// A screen controller is moving, or was the last input to move before stopping.
    bool uses_screen_controller = false;
    JumpInput jump{};
};

}  // namespace vw::client
