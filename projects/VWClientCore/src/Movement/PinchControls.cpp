#include <VWClientCore/Movement/PinchControls.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {

WalkInput PinchControls::read(const HeldPinches& pinches, float head_yaw) {
    WalkInput input;
    if (pinches.walking) {
        const auto metres = pull(walking_, *pinches.walking, head_yaw);
        const auto length = std::hypot(metres.right, metres.forward);
        if (length > kStillMetres) {
            const auto share =
                std::min((length - kStillMetres) / (kFullPushMetres - kStillMetres), 1.0F);
            input.right = metres.right / length * share;
            input.forward = metres.forward / length * share;
        }
    }
    if (pinches.turning) {
        if (pinches.turning->number != turning_.number) {
            turned_at_ = 0.0F;
        }
        const auto dragged = pull(turning_, *pinches.turning, head_yaw).right - turned_at_;
        input.turns_right = static_cast<int>(dragged / kMetresPerTurn);
        turned_at_ += static_cast<float>(input.turns_right) * kMetresPerTurn;
    }
    return input;
}

WalkInput PinchControls::pull(Grip& grip, const Pinch& pinch, float head_yaw) {
    if (grip.number != pinch.number) {
        grip = {pinch.number, pinch.x, pinch.z, head_yaw};
    }
    const auto x = pinch.x - grip.x;
    const auto z = pinch.z - grip.z;
    const auto c = std::cos(grip.head_yaw);
    const auto s = std::sin(grip.head_yaw);
    return {.right = x * c - z * s, .forward = -x * s - z * c};
}

}  // namespace vw::client
