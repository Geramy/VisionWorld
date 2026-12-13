#pragma once

#import <Metal/Metal.h>

#include <simd/simd.h>

#include <cstddef>

namespace vw::client {

/// How a headset with an M5 draws: a wide view, finest in the middle. A picture that is equally fine
/// everywhere makes people straight ahead look cheaper than they are, and the sides dearer.
///
/// From the startup.log of a headset on 12 December 2026: how far each eye sees, pixels for a degree at
/// fifteen places, and 8.13 million pixels in all. What lies between those places is guessed.
struct HeadsetEyes {
    /// In points of the middle, where a point is a pixel.
    [[nodiscard]] static MTLSize screen();
    /// The right eye sees the mirror image of the left one.
    [[nodiscard]] static id<MTLRasterizationRateMap> make_rates(id<MTLDevice> device);
    /// 0 is the left eye.
    [[nodiscard]] static simd_float4x4 clip_from_eye(std::size_t eye);
};

}  // namespace vw::client
