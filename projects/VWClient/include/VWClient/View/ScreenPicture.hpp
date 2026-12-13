#pragma once

#include <VWClient/Render/EyePicture.hpp>
#include <VWClient/Render/GroundMask.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClientCore/Touch/ScreenEye.hpp>

#include <TargetConditionals.h>

namespace vw::client {

/// Says in plain Metal what a screen wants drawn.
class ScreenPicture {
public:
    /// A simulator cannot keep a GroundMask apart from the depth.
    static constexpr PipelineFactory::Formats kFormats{.color = MTLPixelFormatBGRA8Unorm_sRGB,
                                                       .depth = TARGET_OS_SIMULATOR
                                                                    ? MTLPixelFormatDepth32Float_Stencil8
                                                                    : MTLPixelFormatDepth32Float,
                                                       .view_count = 1};

    explicit ScreenPicture(id<MTLDevice> device) : device_(device), ground_(device) {}

    /// `shown_at` is in seconds.
    [[nodiscard]] EyePicture into(id<MTLTexture> color, const ScreenEye& eye, double shown_at);
    [[nodiscard]] EyePicture into(id<MTLTexture> color, const simd_float4x4& clip_from_eye, double shown_at);

    /// Where the eye is in the player's room.
    [[nodiscard]] static simd_float4x4 room_from(const HeadPose& head);

private:
    id<MTLDevice> device_;
    id<MTLTexture> depth_;
    GroundMask ground_;
};

}  // namespace vw::client
