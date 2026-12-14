#include <VWClientCore/Touch/ScreenSteering.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace vw::client {

WalkInput ScreenSteering::read(Sticks sticks, WalkInput touch, WalkInput keys, bool is_paused) {
    const bool clicked = sticks.is_pressed && !was_pressed_;
    was_pressed_ = sticks.is_pressed;
    const auto jumps = stick_.fresh_jump(sticks, !is_paused);
    if (is_paused) {
        return {.uses_screen_controller = was_using_controller_};
    }
    if (clicked) {
        is_running_ = !is_running_;
    }

    // On screens the right stick turns the view, and a click latches running.
    sticks.right_x = 0.0F;
    sticks.is_pressed = is_running_;
    const std::array inputs{touch, keys, StickControls::read(sticks)};
    const auto strength = [](const WalkInput& input) {
        return std::hypot(input.right, input.forward);
    };
    const auto strongest = std::ranges::max_element(inputs, {}, strength);
    auto input = *strongest;
    if (input.right != 0.0F || input.forward != 0.0F) {
        was_using_controller_ = strongest == inputs.end() - 1;
    }
    input.uses_screen_controller = was_using_controller_;
    input.jump = {.jumps = jumps, .controller_press = jumps};
    return input;
}

}  // namespace vw::client
