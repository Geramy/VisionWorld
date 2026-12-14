#pragma once

#include <VWClientCore/Movement/WalkInput.hpp>

namespace vw::client {

/// A game controller's thumbsticks, from -1 to 1. Up and right are positive.
struct Sticks {
    float left_x = 0.0F;
    float left_y = 0.0F;
    float right_x = 0.0F;
    float right_y = 0.0F;
    /// Whether the left stick is pressed down.
    bool is_pressed = false;
    /// Whether the lowest of the four buttons is.
    bool is_jumping = false;
};

/// The left stick walks, and runs while it is pressed down. Each push of the right stick to a side is one turn.
class StickControls {
public:
    static constexpr float kStill = 0.15F;
    static constexpr float kTurnAt = 0.7F;
    static constexpr float kReadyAt = 0.3F;

    [[nodiscard]] WalkInput read(const Sticks& sticks);
    /// Consume a button sample even when a menu has the controller.
    [[nodiscard]] bool fresh_jump(const Sticks& sticks, bool may_jump = true);

private:
    bool is_ready_ = true;
    bool was_jumping_ = false;
    bool was_jump_blocked_ = false;
};

}  // namespace vw::client
