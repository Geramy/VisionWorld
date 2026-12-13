#include <VWClient/Hud/RoundButtonPass.hpp>

#include <VWClientCore/Menu/SideButtons.hpp>

namespace vw::client {

RoundButtonPass::RoundButtonPass(const PipelineFactory& factory, id<MTLDevice> device)
    : pipeline_(factory.make_pipeline(@"round_button_vertex", @"round_button_fragment",
                                      Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::CoverAll)),
      pictures_(device) {}

std::optional<VWRoundButton> RoundButtonPass::button(std::size_t number,
                                                     const std::optional<ViewPlace>& place,
                                                     const ButtonLook& look,
                                                     const RestLook& rest) const {
    if (!place || number >= pictures_.count()) {
        return std::nullopt;
    }
    const auto radius = SideButtons::kRadiusMetres * rest.size;
    return VWRoundButton{.centre = place->centre,
                         .right = place->right * radius,
                         .up = place->up * radius,
                         .disc = {},
                         .level = 0.0F,
                         .pressed = look.pressed,
                         .picture = static_cast<unsigned int>(look.is_arrow ? pictures_.arrow() : number),
                         .opacity = rest.opacity * look.out,
                         .lit = look.is_on ? 1.0F : 0.0F};
}

void RoundButtonPass::encode(id<MTLRenderCommandEncoder> encoder,
                             std::span<const VWRoundButton> buttons) const {
    if (buttons.empty()) {
        return;
    }
    const float half_side = ButtonPictures::kHalfSide;
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setVertexBytes:buttons.data()
                     length:buttons.size_bytes()
                    atIndex:VWBufferIndexRoundButton];
    [encoder setVertexBytes:&half_side length:sizeof(half_side) atIndex:VWBufferIndexButtonSide];
    [encoder setFragmentTexture:pictures_.texture() atIndex:VWTextureIndexPicture];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip
                vertexStart:0
                vertexCount:4
              instanceCount:buttons.size()];
}

}  // namespace vw::client
