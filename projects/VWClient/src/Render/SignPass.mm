#include <VWClient/Render/SignPass.hpp>

#include <VWClient/Render/ShaderTypes.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace vw::client {
namespace {

constexpr HeadFollower::Settings kBelowTheMiddle{.pitch = -0.2F,
                                                 .metres = 1.5F,
                                                 .still_pitch = -0.1F,
                                                 .still_radius = 0.3F,
                                                 .lowest = -0.5F,
                                                 .highest = 0.3F};

HeadPose pose_of(const simd_float4x4& room_from_head) {
    const auto place = room_from_head.columns[3];
    const auto ahead = -room_from_head.columns[2];
    return {place.x, place.y, place.z, std::atan2(-ahead.x, -ahead.z),
            std::asin(std::clamp(ahead.y, -1.0F, 1.0F))};
}

}  // namespace

SignPass::SignPass(const PipelineFactory& factory, id<MTLDevice> device, SignNews& news)
    : device_(device),
      pipeline_(factory.make_pipeline(@"sign_vertex", @"sign_fragment", Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::TestAndWrite)),
      news_(news),
      follower_(kBelowTheMiddle) {}

void SignPass::encode(id<MTLRenderCommandEncoder> encoder, const simd_float4x4& room_from_head,
                      const simd_float4x4& world_from_room) {
    const auto seconds = seconds_passed();
    take_news();
    fade(seconds);
    const auto place = follower_.follow(pose_of(room_from_head), seconds);
    if (picture_ == nil || opacity_ <= 0.0F) {
        return;
    }
    const auto c = std::cos(place.yaw);
    const auto s = std::sin(place.yaw);
    const simd_float3 to_viewer{s * std::cos(place.pitch), -std::sin(place.pitch),
                                c * std::cos(place.pitch)};
    const simd_float3 right{c, 0, -s};
    const auto up = simd_cross(to_viewer, right);
    const auto in_world = [&](simd_float3 v, float w) {
        return simd_mul(world_from_room, simd_make_float4(v, w)).xyz;
    };
    const VWSign sign{in_world(simd_float3{place.x, place.y, place.z}, 1), in_world(right * half_size_.x, 0),
                      in_world(up * half_size_.y, 0), opacity_};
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
