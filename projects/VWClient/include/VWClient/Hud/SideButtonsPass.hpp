#pragma once

#include <VWClient/Hud/ButtonPictures.hpp>
#include <VWClient/Hud/PlayerHud.hpp>
#include <VWClient/Menu/ButtonLook.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClientCore/Hud/ButtonGroup.hpp>

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace vw::client {

/// Draws the round buttons in the player's view, dark discs with the light rim of the
/// small map. Where they are at the sides, "-ButtonsOnRight YES" takes the other one.
class SideButtonsPass {
public:
    SideButtonsPass(const PipelineFactory& factory, id<MTLDevice> device);

    enum class Shown : std::uint8_t {
        Yes,
        /// Not now, but the rest of the row stays where it is.
        KeepsPlace,
        /// The system shows them at this place; see GrownRowLink.
        Elsewhere,
        No
    };

    /// Call before encode().
    void prepare(PlayerHud& hud, std::span<const ButtonLook> buttons, Shown shown);
    void encode(id<MTLRenderCommandEncoder> encoder, const PlayerHud& hud,
                std::span<const ButtonLook> buttons) const;

    /// Where each is in the player's room, as last prepared.
    [[nodiscard]] std::span<const ButtonGroup::Place> places() const { return places_; }
    /// The same, also while the system shows them.
    [[nodiscard]] std::span<const ButtonGroup::Place> row() const { return row_; }

private:
    void hang(PlayerHud& hud, std::span<const ButtonLook> buttons, bool is_hidden);

    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    ButtonPictures pictures_;
    std::vector<ButtonGroup::Place> places_;
    std::vector<ButtonGroup::Place> row_;
    Shown shown_ = Shown::Yes;
    /// Where they were last hung.
    std::optional<HudPoint> point_;
};

}  // namespace vw::client
