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

/// Draws round buttons into the view: discs of light glass, each with a symbol; see Glass.h.
class RoundButtonPass {
public:
    RoundButtonPass(const PipelineFactory& factory, id<MTLDevice> device);

    /// Call once a frame with all that may be drawn. It paints their symbols when one changed,
    /// in a bar with their names below.
    void prepare(std::span<const ButtonLook> looks, bool has_names) {
        pictures_.update(looks, has_names);
    }

    /// How the one with that number in prepare() is drawn at `place`. Empty while it has no
    /// place or no picture.
    [[nodiscard]] std::optional<VWRoundButton> button(std::size_t number,
                                                      const std::optional<ViewPlace>& place,
                                                      const ButtonLook& look,
                                                      const RestLook& rest) const;
    void encode(id<MTLRenderCommandEncoder> encoder, std::span<const VWRoundButton> buttons) const;

private:
    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    ButtonPictures pictures_;
};

}  // namespace vw::client
