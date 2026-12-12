#pragma once

#include <VWClient/Hud/ButtonPictures.hpp>
#include <VWClient/Hud/PlayerHud.hpp>
#include <VWClient/Menu/ButtonLook.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClientCore/Hud/ButtonGroup.hpp>

#include <optional>
#include <span>
#include <vector>

namespace vw::client {

/// Draws the round buttons at the side of the view, dark discs with the light rim of the
/// small map. Launch with "-ButtonsOnRight YES" to have them at the other side.
class SideButtonsPass {
public:
    SideButtonsPass(const PipelineFactory& factory, id<MTLDevice> device);

    /// Call before encode(). The large map hides them.
    void prepare(PlayerHud& hud, std::span<const ButtonLook> buttons, bool is_hidden);
    void encode(id<MTLRenderCommandEncoder> encoder, const PlayerHud& hud,
                std::span<const ButtonLook> buttons) const;

    /// Where each is in the player's room, as last prepared.
    [[nodiscard]] std::span<const ButtonGroup::Place> places() const { return places_; }

private:
    void hang(PlayerHud& hud, std::span<const ButtonLook> buttons, bool is_hidden);

    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    ButtonPictures pictures_;
    std::vector<ButtonGroup::Place> places_;
    /// Where they were last hung.
    std::optional<HudPoint> point_;
};

}  // namespace vw::client
