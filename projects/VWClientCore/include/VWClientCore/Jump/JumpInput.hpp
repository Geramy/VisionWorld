#pragma once

namespace vw::client {

struct JumpInput {
    /// For one frame, when the player wants to jump.
    bool jumps = false;
    /// How far their own hop has them off the floor already.
    float own_metres_up = 0.0F;
};

}  // namespace vw::client
