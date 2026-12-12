#pragma once

#import <CoreGraphics/CoreGraphics.h>

#include <VWClient/Sign/SignPicture.hpp>

namespace vw::client {

/// Turns an image into what a sign can show.
class SignPainter {
public:
    /// Null for no image.
    [[nodiscard]] static std::shared_ptr<const SignPicture> paint(CGImageRef image,
                                                                  float metres_wide);
};

}  // namespace vw::client
