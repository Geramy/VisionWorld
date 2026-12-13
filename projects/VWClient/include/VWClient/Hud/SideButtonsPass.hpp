#pragma once

#include <VWClient/Hud/MenuStripPass.hpp>
#include <VWClient/Hud/PlayerHud.hpp>
#include <VWClient/Hud/RoundButtonPass.hpp>
#include <VWClient/Menu/ButtonLook.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClientCore/Hud/ButtonGroup.hpp>

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace vw::client {

/// Draws the round buttons that open pages of the menu. In a headset all but the first one slide
/// out of it, along a strip of glass; see MenuBar.
class SideButtonsPass {
public:
    SideButtonsPass(const PipelineFactory& factory, id<MTLDevice> device);

    enum class Shown : std::uint8_t {
        Yes,
        /// Not now, but the rest of the row stays where it is.
        KeepsPlace,
        No
    };

    /// Call before encode().
    void prepare(PlayerHud& hud, std::span<const ButtonLook> buttons, Shown shown);
    void encode(id<MTLRenderCommandEncoder> encoder, const PlayerHud& hud,
                std::span<const ButtonLook> buttons) const;

    /// Where each is in the player's room, as last prepared.
    [[nodiscard]] std::span<const ButtonGroup::Place> places() const { return places_; }

private:
    void hang(PlayerHud& hud, std::span<const ButtonLook> buttons, bool is_hung);
    /// On its way out of the first one, if it is not there yet.
    [[nodiscard]] std::optional<ViewPlace> place_of(const PlayerHud& hud,
                                                    std::span<const ButtonLook> buttons,
                                                    std::size_t number) const;
    void encode_strip(id<MTLRenderCommandEncoder> encoder, const PlayerHud& hud,
                      std::span<const ButtonLook> buttons) const;

    RoundButtonPass drawing_;
    MenuStripPass strip_;
    std::vector<ButtonGroup::Place> places_;
    Shown shown_ = Shown::Yes;
    bool is_hung_ = false;
    bool was_bar_ = false;
};

}  // namespace vw::client
