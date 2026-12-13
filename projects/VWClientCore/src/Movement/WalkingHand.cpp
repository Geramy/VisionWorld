#include <VWClientCore/Movement/WalkingHand.hpp>

namespace vw::client {

std::optional<Pinch> WalkingHand::choose(const HeldPinches& pinches) {
    std::optional<Pinch> first;
    for (const auto& pinch : {pinches.walking, pinches.other}) {
        if (!pinch) {
            continue;
        }
        if (pinch->number == walking_) {
            return pinch;
        }
        if (!first || pinch->number < first->number) {
            first = pinch;
        }
    }
    walking_ = first ? first->number : 0;
    return first;
}

}  // namespace vw::client
