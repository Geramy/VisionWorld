#pragma once

#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Sign/SignPicture.hpp>

#include <simd/simd.h>

#include <chrono>

namespace vw::client {

/// Draws a small sign at a fixed place below the middle of the view.
class SignPass {
public:
    /// `news` must outlive this.
    SignPass(const PipelineFactory& factory, id<MTLDevice> device, SignNews& news);

    void encode(id<MTLRenderCommandEncoder> encoder, const simd_float4x4& world_from_head);

private:
    /// Since the last frame.
    [[nodiscard]] float seconds_passed();
    void take_news();
    void fade(float seconds);

    id<MTLDevice> device_;
    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    SignNews& news_;
    id<MTLTexture> picture_;
    simd_float2 half_size_{};
    bool is_wanted_ = false;
    float opacity_ = 0.0F;
    std::chrono::steady_clock::time_point drawn_at_ = std::chrono::steady_clock::now();
};

}  // namespace vw::client
