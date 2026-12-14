#pragma once

#include <VWClientCore/Movement/StickControls.hpp>

namespace vw::client {

/// Chooses between a screen's movement inputs and remembers which one let go.
class ScreenSteering {
public:
    [[nodiscard]] WalkInput read(Sticks sticks, WalkInput touch, WalkInput keys, bool is_paused);

private:
    StickControls stick_;
    bool is_running_ = true;
    bool was_pressed_ = false;
    bool was_using_controller_ = false;
};

}  // namespace vw::client
