#include <VWClient/Input/StickReader.hpp>

#import <GameController/GameController.h>

namespace vw::client {

Sticks StickReader::read() {
    GCExtendedGamepad* pad = GCController.current.extendedGamepad;
    if (pad == nil) {
        return {};
    }
    return {.left_x = pad.leftThumbstick.xAxis.value,
            .left_y = pad.leftThumbstick.yAxis.value,
            .right_x = pad.rightThumbstick.xAxis.value,
            .is_pressed = static_cast<bool>(pad.leftThumbstickButton.isPressed)};
}

}  // namespace vw::client
