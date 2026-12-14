#pragma once

#include <VWClient/Input/HandReader.hpp>
#include <VWClient/Menu/ButtonLook.hpp>
#include <VWClient/Menu/MenuLink.hpp>
#include <VWClient/Voice/MicrophoneLook.hpp>
#include <VWClientCore/Hud/ButtonGroup.hpp>
#include <VWClientCore/Menu/MenuBar.hpp>
#include <VWClientCore/Menu/SideButtons.hpp>
#include <VWClientCore/View/HeadPose.hpp>

#include <cstddef>
#include <span>
#include <string_view>
#include <vector>

namespace vw::client {

/// Opens and closes pages of the menu when the player looks at a round button in their view
/// and pinches, and switches the microphone with its own.
class SideMenu {
public:
    /// Both must outlive this.
    SideMenu(HandReader& hands, const MenuLink& menu, SideButtons::Form form);

    /// Once a frame, before anyone walks with the pinches. `places` is where looks() and
    /// then the microphone are in the player's room, and `map` is the same for the small map.
    void update(std::span<const ButtonGroup::Place> places, const ButtonGroup::Place& map,
                const HeadPose& head, float seconds);

    void controller(VWControllerWorldCommand command, std::span<const ButtonGroup::Place> places);
    void lose_controller() { selected_.reset(); }
    [[nodiscard]] bool has_controller() const { return selected_.has_value(); }

    /// The buttons that are there, from left to right.
    [[nodiscard]] std::span<const ButtonLook> looks() const { return looks_; }
    [[nodiscard]] const MicrophoneLook& microphone() const { return microphone_; }

private:
    [[nodiscard]] std::string_view name_of(std::size_t number) const;
    void press(const SideButtons::Shown& button);
    void press(std::size_t number);
    void update_looks();
    void update_microphone();

    HandReader& hands_;
    const MenuLink& menu_;
    SideButtons::Form form_;
    std::vector<SideButtons::Shown> shown_;
    /// Where they stand in a row, all are always there.
    ButtonGroup row_;
    MenuBar bar_;
    std::vector<ButtonLook> looks_;
    MicrophoneLook microphone_;
    std::optional<std::size_t> selected_;
};

}  // namespace vw::client
