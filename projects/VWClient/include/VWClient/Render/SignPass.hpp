#pragma once

#include <VWClient/Hud/PlayerHud.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Sign/SignPicture.hpp>

#include <simd/simd.h>

namespace vw::client {

/// Draws a small sign in the player's view.
class SignPass {
public:
    /// `item` says where; its size comes with the picture. `news` must outlive this.
    SignPass(const PipelineFactory& factory, id<MTLDevice> device, HudItem item, SignNews& news);

    void encode(id<MTLRenderCommandEncoder> encoder, PlayerHud& hud);

private:
    void take_news(PlayerHud& hud);
    void fade(PlayerHud& hud);

    id<MTLDevice> device_;
    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    HudItem item_;
    SignNews& news_;
    id<MTLTexture> picture_;
    simd_float2 half_size_{};
    bool is_wanted_ = false;
    float opacity_ = 0.0F;
};

}  // namespace vw::client
