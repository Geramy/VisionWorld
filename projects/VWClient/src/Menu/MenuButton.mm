#include <VWClient/Menu/MenuButton.hpp>

#include <algorithm>
#include <span>

namespace vw::client {

void MenuButton::update(const std::optional<RoundTarget>& place,
                        const std::optional<RoundTarget>& map, float seconds) {
    const auto beside = map ? std::span{&*map, 1} : std::span<const RoundTarget>{};
    const auto press = button_.update(hands_.claims(), place, seconds, beside);
    if (press != RoundButton::Press::None) {
        menu_.on_asked();
    }
    constexpr float kDownSeconds = 0.06F;
    constexpr float kUpSeconds = 0.2F;
    pressed_ += button_.is_pressed() ? seconds / kDownSeconds : -seconds / kUpSeconds;
    pressed_ = std::clamp(pressed_, 0.0F, 1.0F);
}

}  // namespace vw::client
