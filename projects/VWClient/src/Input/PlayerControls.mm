#include <VWClient/Input/PlayerControls.hpp>

#include <VWClient/Input/StickReader.hpp>

#include <cmath>

namespace vw::client {

WalkInput PlayerControls::read(const PlayerStance& head, float seconds) {
    const auto& held = hands_.held();
    const auto& pinch = held.walking;
    const auto sticks_now = StickReader::read();
    if (is_paused_) {
        ignored_pinch_ = pinch ? pinch->number : ignored_pinch_;
        static_cast<void>(sticks_.read(sticks_now));
        return {};
    }
    const bool counts = pinch && pinch->number != ignored_pinch_;
    auto input = pinches_.read(counts ? pinch : std::nullopt, head, seconds);
    const auto sticks = sticks_.read(sticks_now);
    if (std::hypot(sticks.right, sticks.forward) > std::hypot(input.right, input.forward)) {
        input.right = sticks.right;
        input.forward = sticks.forward;
    }
    input.turns_right += sticks.turns_right;
    return input;
}

void PlayerControls::set_paused(bool is_paused) {
    is_paused_ = is_paused;
}

}  // namespace vw::client
