#include <VWClientCore/Movement/PinchClaims.hpp>

#include <algorithm>
#include <utility>

namespace vw::client {

void PinchClaims::update(const HeldPinches& held) {
    held_ = held;
    share_out();
}

void PinchClaims::claim(std::uint32_t number) {
    if (held_.walking && held_.walking->number == number) {
        numbers_[0] = number;
    } else if (held_.other && held_.other->number == number) {
        numbers_[1] = number;
    }
    share_out();
}

bool PinchClaims::is_claimed(const std::optional<Pinch>& pinch) const {
    return pinch && std::ranges::find(numbers_, pinch->number) != numbers_.end();
}

void PinchClaims::share_out() {
    unclaimed_ = held_;
    claimed_ = {};
    if (is_claimed(held_.walking)) {
        std::swap(unclaimed_.walking, claimed_.walking);
    }
    if (is_claimed(held_.other)) {
        std::swap(unclaimed_.other, claimed_.other);
    }
}

}  // namespace vw::client
