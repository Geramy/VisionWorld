#include <VWClientCore/Hud/ButtonGroup.hpp>

#include <algorithm>

namespace vw::client {

std::optional<std::size_t> ButtonGroup::update(PinchClaims& pinches, std::span<const Place> places,
                                               const Place& beside, float seconds) {
    constexpr float kDownSeconds = 0.06F;
    constexpr float kUpSeconds = 0.2F;
    std::optional<std::size_t> pinched;
    for (std::size_t i = 0; i < buttons_.size(); ++i) {
        const auto place = i < places.size() ? places[i] : Place{};
        std::vector<RoundTarget> others;
        for (std::size_t j = 0; j < places.size(); ++j) {
            if (j != i && places[j]) {
                others.push_back(*places[j]);
            }
        }
        if (beside) {
            others.push_back(*beside);
        }
        auto& [button, pressed] = buttons_[i];
        if (button.update(pinches, place, seconds, others) != RoundButton::Press::None) {
            pinched = i;
        }
        pressed += button.is_pressed() ? seconds / kDownSeconds : -seconds / kUpSeconds;
        pressed = std::clamp(pressed, 0.0F, 1.0F);
    }
    return pinched;
}

std::optional<ButtonGroup::Missed> ButtonGroup::missed() const {
    for (std::size_t i = 0; i < buttons_.size(); ++i) {
        if (const auto why = buttons_[i].button.ignored(); why != RoundButton::Ignored::No) {
            return Missed{i, why};
        }
    }
    return std::nullopt;
}

}  // namespace vw::client
