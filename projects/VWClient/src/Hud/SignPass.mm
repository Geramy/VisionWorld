#include <VWClient/Hud/SignPass.hpp>

#include <VWClient/Render/ShaderTypes.h>

#include <algorithm>
#include <utility>

namespace vw::client {

SignPass::SignPass(const PipelineFactory& factory, id<MTLDevice> device, HudItem item,
                   SignNews& news)
    : device_(device),
      pipeline_(factory.make_pipeline(@"sign_vertex", @"sign_fragment", Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::CoverAll)),
      item_(std::move(item)),
      news_(news) {}

void SignPass::encode(id<MTLRenderCommandEncoder> encoder, PlayerHud& hud) {
    take_news(hud);
    fade(hud);
    const auto place = hud.place_of(item_.name, item_.owner);
    if (!place || opacity_ <= 0.0F) {
        return;
    }
    const VWSign sign{place->centre, place->right * half_size_.x, place->up * half_size_.y,
                      opacity_};
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setVertexBytes:&sign length:sizeof(sign) atIndex:VWBufferIndexSign];
    [encoder setFragmentTexture:picture_ atIndex:VWTextureIndexPicture];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
}

void SignPass::take_news(PlayerHud& hud) {
    const auto* news = news_.take();
    if (news == nullptr) {
        return;
    }
    const auto& sign = *news;
    is_wanted_ = sign != nullptr;
    if (!is_wanted_) {
        return;
    }
    MTLTextureDescriptor* descriptor =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm_sRGB
                                                           width:sign->width
                                                          height:sign->height
                                                       mipmapped:NO];
    picture_ = [device_ newTextureWithDescriptor:descriptor];
    [picture_ replaceRegion:MTLRegionMake2D(0, 0, sign->width, sign->height)
                mipmapLevel:0
                  withBytes:sign->pixels.data()
                bytesPerRow:sign->width * 4];
    const auto shape = static_cast<float>(sign->height) / static_cast<float>(sign->width);
    half_size_ = simd_float2{1.0F, shape} * sign->metres_wide / 2;
    item_.half_width_metres = half_size_.x;
    item_.half_height_metres = half_size_.y;
    hud.put(item_);
}

void SignPass::fade(PlayerHud& hud) {
    constexpr float kFadeSeconds = 0.3F;
    const auto change = hud.seconds() / kFadeSeconds;
    const auto before =
        std::exchange(opacity_, std::clamp(opacity_ + (is_wanted_ ? change : -change), 0.0F, 1.0F));
    if (before > 0.0F && opacity_ <= 0.0F) {
        hud.take_off(item_.name, item_.owner);
    }
}

}  // namespace vw::client
