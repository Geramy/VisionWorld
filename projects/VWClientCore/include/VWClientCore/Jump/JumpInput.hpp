#pragma once

namespace vw::client {

struct JumpInput {
    /// For one frame, when the player wants to jump.
    bool jumps = false;
    /// The jump came from a new controller A press, which can also start the extra arc.
    bool controller_press = false;
    /// How far their own hop has them off the floor already.
    float own_metres_up = 0.0F;
};

}  // namespace vw::client
