#include <VWClient/Render/SignPass.hpp>

#include <VWClient/Render/ShaderTypes.h>
#include <VWClient/Render/ViewPlace.hpp>

#include <algorithm>
#include <utility>

namespace vw::client {
namespace {

/// Below the middle of the view, in radians.
constexpr float kPitch = -0.2F;
constexpr float kMetres = 1.5F;

}  // namespace

SignPass::SignPass(const PipelineFactory& factory, id<MTLDevice> device, SignNews& news)
    : device_(device),
      pipeline_(factory.make_pipeline(@"sign_vertex", @"sign_fragment", Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::CoverAll)),
      news_(news) {}

void SignPass::encode(id<MTLRenderCommandEncoder> encoder, const simd_float4x4& world_from_head) {
    const auto seconds = seconds_passed();
    take_news();
    fade(seconds);
    if (picture_ == nil || opacity_ <= 0.0F) {
        return;
    }
    const auto place = ViewPlace::at(world_from_head, 0.0F, kPitch, kMetres);
    const VWSign sign{place.centre, place.right * half_size_.x, place.up * half_size_.y, opacity_};
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setVertexBytes:&sign length:sizeof(sign) atIndex:VWBufferIndexSign];
    [encoder setFragmentTexture:picture_ atIndex:VWTextureIndexSign];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
}

float SignPass::seconds_passed() {
    constexpr float kLongestFrame = 0.1F;
    const auto now = std::chrono::steady_clock::now();
    const std::chrono::duration<float> passed = now - std::exchange(drawn_at_, now);
    return std::min(passed.count(), kLongestFrame);
}

void SignPass::take_news() {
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
}

void SignPass::fade(float seconds) {
    constexpr float kFadeSeconds = 0.3F;
    const auto change = seconds / kFadeSeconds;
    opacity_ = std::clamp(opacity_ + (is_wanted_ ? change : -change), 0.0F, 1.0F);
}

}  // namespace vw::client
