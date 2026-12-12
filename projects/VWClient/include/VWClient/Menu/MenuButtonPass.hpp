#pragma once

#include <VWClient/Hud/PlayerHud.hpp>
#include <VWClient/Hud/RoundButtonPass.hpp>
#include <VWClientCore/View/RoundTarget.hpp>

#include <optional>

namespace vw::client {

/// Draws the button that opens the menu: a round one with three lines, next to
/// the small map or where that would be.
class MenuButtonPass {
public:
    explicit MenuButtonPass(const PipelineFactory& factory) : drawing_(factory) {}

    /// Call before encode(). The large map hides the button.
    void hang(PlayerHud& hud, bool is_hidden);

    /// `pressed` is from 0 to 1.
    void encode(id<MTLRenderCommandEncoder> encoder, const PlayerHud& hud, float pressed);

    /// The button in the player's room, as last drawn.
    [[nodiscard]] const std::optional<RoundTarget>& target() const { return target_; }

private:
    RoundButtonPass drawing_;
    std::optional<RoundTarget> target_;
    /// Where it was last hung.
    std::optional<HudPoint> point_;
};

}  // namespace vw::client
