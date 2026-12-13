#include <VWClientCore/Movement/PinchClaims.hpp>

#include <algorithm>
#include <utility>

namespace vw::client {

void PinchClaims::update(const HeldPinches& held) {
    held_ = held;
    share_out();
}

void PinchClaims::claim(std::uint32_t number, std::string_view taker) {
    if (held_.walking && held_.walking->number == number) {
        numbers_[0] = number;
        takers_[0] = taker;
    } else if (held_.other && held_.other->number == number) {
        numbers_[1] = number;
        takers_[1] = taker;
    }
    share_out();
}

void PinchClaims::give_back(std::uint32_t number) {
    std::ranges::replace(numbers_, number, 0U);
    share_out();
}

std::string_view PinchClaims::taker_of(std::uint32_t number) const {
    const auto found = std::ranges::find(numbers_, number);
    return number != 0 && found != numbers_.end()
               ? takers_[static_cast<std::size_t>(found - numbers_.begin())]
               : std::string_view{};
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
