#include <VWClient/Input/PlayerControls.hpp>

#include <VWClient/Input/StickReader.hpp>

#include <cmath>

namespace vw::client {

WalkInput PlayerControls::read(float head_yaw, float seconds) {
    const auto& pinches = script_.is_on() ? script_.advance(seconds) : hands_.held();
    auto input = pinches_.read(pinches, head_yaw);
    const auto sticks = sticks_.read(StickReader::read());
    if (std::hypot(sticks.right, sticks.forward) > std::hypot(input.right, input.forward)) {
        input.right = sticks.right;
        input.forward = sticks.forward;
    }
    input.turns_right += sticks.turns_right;
    return input;
}

}  // namespace vw::client
