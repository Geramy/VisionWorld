#pragma once

#include <VWClient/Input/HandReader.hpp>
#include <VWClient/Menu/MenuLink.hpp>
#include <VWClientCore/Hud/RoundButton.hpp>

#include <optional>

namespace vw::client {

/// Opens and closes the menu when the player looks at its button and pinches.
class MenuButton {
public:
    /// Both must outlive this.
    MenuButton(HandReader& hands, const MenuLink& menu) : hands_(hands), menu_(menu) {}

    /// Once a frame, before anyone walks with the pinches. `place` is where the button is
    /// in the player's room, or empty while it is hidden, and `map` is the same for the small
    /// map beside it.
    void update(const std::optional<RoundTarget>& place, const std::optional<RoundTarget>& map,
                float seconds);

    /// From 0 to 1, so that the button is seen to go down and come up again.
    [[nodiscard]] float pressed() const { return pressed_; }

private:
    HandReader& hands_;
    const MenuLink& menu_;
    RoundButton button_;
    float pressed_ = 0.0F;
};

}  // namespace vw::client
