#include <VWClientCore/Movement/StickControls.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace vw::client {

WalkInput StickControls::read(const Sticks& sticks) {
    WalkInput input;
    const auto push = std::hypot(sticks.left_x, sticks.left_y);
    if (push > kStill) {
        const auto share = std::min((push - kStill) / (1.0F - kStill), 1.0F);
        input.right = sticks.left_x / push * share;
        input.forward = sticks.left_y / push * share;
        input.run = sticks.is_pressed ? share : 0.0F;
    }
    const auto aside = std::abs(sticks.right_x);
    if (is_ready_ && aside > kTurnAt) {
        input.turns_right = sticks.right_x > 0.0F ? 1 : -1;
        is_ready_ = false;
    } else if (aside < kReadyAt) {
        is_ready_ = true;
    }
    return input;
}

bool StickControls::fresh_jump(const Sticks& sticks, bool may_jump) {
    const auto was_jumping = std::exchange(was_jumping_, sticks.is_jumping);
    // A can close a menu between pictures, before this thread ever reads it down.
    const auto was_blocked = std::exchange(was_jump_blocked_, !may_jump);
    return may_jump && !was_blocked && sticks.is_jumping && !was_jumping;
}

}  // namespace vw::client
