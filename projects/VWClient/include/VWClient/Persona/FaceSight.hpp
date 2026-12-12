#pragma once

#import <CoreVideo/CoreVideo.h>
#import <Vision/Vision.h>

#include <cstdint>
#include <optional>

namespace vw::client {

/// What can be measured of the face in one picture.
struct FaceSight {
    /// So many points were found on it.
    std::size_t points;
    /// Divided by the distance of the eyes, so that it does not matter how near the face is.
    float mouth_open;
    float eyes_open;
    /// As seen on a screen, 0xRRGGBB.
    std::uint32_t forehead;
    std::uint32_t cheeks;

    /// Empty when there is no face. The picture has four bytes for each pixel, blue first.
    static std::optional<FaceSight> in(CVPixelBufferRef picture, CGImagePropertyOrientation orientation);
};

}  // namespace vw::client
