#pragma once

#include <VWClient/Input/HandReader.hpp>
#include <VWClient/Menu/ButtonLook.hpp>
#include <VWClient/Menu/MenuLink.hpp>
#include <VWClient/Voice/MicrophoneLook.hpp>
#include <VWClientCore/Hud/ButtonGroup.hpp>
#include <VWClientCore/Menu/SideButtons.hpp>

#include <span>
#include <vector>

namespace vw::client {

/// Opens and closes pages of the menu when the player looks at a button at the side of
/// their view and pinches, and switches the microphone with the one below them.
class SideMenu {
public:
    /// Both must outlive this.
    SideMenu(HandReader& hands, const MenuLink& menu);

    /// Once a frame, before anyone walks with the pinches. `places` is where looks() and
    /// then the microphone are in the player's room, and `map` is the same for the small map.
    void update(std::span<const ButtonGroup::Place> places, const ButtonGroup::Place& map,
                float seconds);

    /// The buttons that are there, from top to bottom.
    [[nodiscard]] std::span<const ButtonLook> looks() const { return looks_; }
    [[nodiscard]] const MicrophoneLook& microphone() const { return microphone_; }

private:
    HandReader& hands_;
    const MenuLink& menu_;
    std::vector<SideButtons::Shown> shown_;
    ButtonGroup buttons_;
    std::vector<ButtonLook> looks_;
    MicrophoneLook microphone_;
};

}  // namespace vw::client
