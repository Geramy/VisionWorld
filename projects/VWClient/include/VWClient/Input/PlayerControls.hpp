#pragma once

#include <VWClient/Debug/ScriptedWalk.hpp>
#include <VWClient/Input/HandReader.hpp>
#include <VWClientCore/Movement/PinchControls.hpp>
#include <VWClientCore/Movement/StickControls.hpp>

namespace vw::client {

/// What the player asks for, from whichever of hands and game controller they use.
class PlayerControls {
public:
    /// `hands` must outlive this.
    explicit PlayerControls(HandReader& hands) : hands_(hands) {}

    [[nodiscard]] WalkInput read(float head_yaw, float seconds);

private:
    HandReader& hands_;
    ScriptedWalk script_;
    PinchControls pinches_;
    StickControls sticks_;
};

}  // namespace vw::client
