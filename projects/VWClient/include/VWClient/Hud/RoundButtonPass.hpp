#pragma once

#include <VWClient/Hud/ButtonPictures.hpp>
#include <VWClient/Hud/PlayerHud.hpp>
#include <VWClient/Menu/ButtonLook.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/ShaderTypes.h>
#include <VWClientCore/Hud/RestLook.hpp>

#include <optional>
#include <span>

namespace vw::client {

/// Draws round buttons of one size into the view: discs with the light rim of the small map,
/// each with a symbol.
class RoundButtonPass {
public:
    /// Dark, as most buttons are.
    static constexpr simd_float3 kDark{0.012F, 0.015F, 0.02F};

    RoundButtonPass(const PipelineFactory& factory, id<MTLDevice> device);

    /// Call once a frame with all that may be drawn. It paints their symbols when one changed.
    void prepare(std::span<const ButtonLook> looks) { pictures_.update(looks); }

    /// How the one with that number in prepare() is drawn at `place`. Empty while it has no
    /// place or no picture.
    [[nodiscard]] std::optional<VWRoundButton> button(std::size_t number,
                                                      const std::optional<ViewPlace>& place,
                                                      float pressed, const RestLook& look) const;
    void encode(id<MTLRenderCommandEncoder> encoder, std::span<const VWRoundButton> buttons) const;

private:
    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    ButtonPictures pictures_;
};

}  // namespace vw::client
