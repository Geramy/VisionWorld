#pragma once

#include <VWClient/Debug/PassTimes.hpp>

#import <Metal/Metal.h>

#include <simd/simd.h>

#include <array>
#include <cstddef>

namespace vw::client {

/// What one frame is drawn into, and from where: two eyes of a headset or the one of a
/// phone. Depth is reversed, with 1 at the near plane and 0 infinitely far.
struct EyePicture {
    static constexpr std::size_t kMostEyes = 2;

    struct Eye {
        /// x to the right, y up and -z ahead.
        simd_float4x4 head_from_eye;
        simd_float4x4 clip_from_eye;
        MTLViewport viewport;
    };

    /// With a layer for each eye, or plain when there is one.
    id<MTLTexture> color;
    id<MTLTexture> depth;
    /// From a GroundMask.
    id<MTLTexture> ground;
    /// Nil where all parts are drawn equally fine.
    id<MTLRasterizationRateMap> rates;
    std::array<Eye, kMostEyes> eyes;
    std::size_t eye_count;
    /// When the player sees it, in seconds.
    double shown_at;
    /// Of the next pass.
    PassStamps stamps = {};

    /// Black and infinitely far at first.
    [[nodiscard]] MTLRenderPassDescriptor* make_pass() const;
    void set_views(id<MTLRenderCommandEncoder> encoder) const;
};

}  // namespace vw::client
