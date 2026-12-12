#include <VWClient/Menu/HoldGesture.hpp>

namespace vw::client {

void HoldGesture::advance(float seconds) {
    const auto& hands = hands_.held();
    const auto hold = hold_.read(hands, seconds);
    ring_ = {hold.progress, hands.other ? hands.other->ray : std::nullopt};
    if (hold.is_complete && menu_.on_hold) {
        menu_.on_hold();
    }
}

}  // namespace vw::client
