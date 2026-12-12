#include <VWClientCore/Movement/WalkingHand.hpp>

#include <algorithm>

namespace vw::client {

std::optional<Pinch> WalkingHand::choose(const HeldPinches& pinches) {
    std::optional<Pinch> first;
    for (const auto& pinch : {pinches.walking, pinches.other}) {
        if (!pinch || pinch->number <= ignored_) {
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

void WalkingHand::ignore(const HeldPinches& pinches) {
    for (const auto& pinch : {pinches.walking, pinches.other}) {
        ignored_ = std::max(ignored_, pinch ? pinch->number : 0);
    }
}

}  // namespace vw::client
