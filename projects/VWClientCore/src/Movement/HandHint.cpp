#include <VWClientCore/Movement/HandHint.hpp>

#include <utility>

namespace vw::client {
namespace {

const Pinch* unnamed(const HeldPinches& held) {
    for (const auto* pinch : {&held.walking, &held.other}) {
        if (*pinch && (*pinch)->hand == Hand::Unknown && (*pinch)->use == PinchUse::Clicks) {
            return &**pinch;
        }
    }
    return nullptr;
}

}  // namespace

void HandHint::update(const HeldPinches& held, WalkingWith walking_with, bool is_tracking,
                      double seconds) {
    const auto* pinch = unnamed(held);
    if (pinch == nullptr || walking_with == WalkingWith::None) {
        return;
    }
    if (pinch->number != pinch_) {
        pinch_ = pinch->number;
        began_at_ = seconds;
        is_told_ = false;
    }
    if (is_told_ || seconds - began_at_ < kHeldSeconds) {
        return;
    }
    is_told_ = true;
    words_ = walking_with == WalkingWith::Right ? "Walk with your right hand." : "Walk with your left hand.";
    words_ += is_tracking ? " Keep it where the headset can see it."
                          : " If you did, allow hand tracking for this app, or choose "
                            "“Walk with: Either hand” in the settings.";
}

std::string HandHint::take() {
    return std::exchange(words_, {});
}

}  // namespace vw::client
