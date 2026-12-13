#pragma once

#include <VWClient/Sign/SignPicture.hpp>

#import <Metal/Metal.h>

#include <cstdint>

namespace vw::client {

/// Brings painted pictures, with their smaller copies, to the graphics chip.
class PictureUpload {
public:
    [[nodiscard]] static id<MTLTexture> sign(id<MTLDevice> device, const SignPicture& picture);

    /// `count` square pictures as layers. In `pixels` each has its smaller copies behind it,
    /// as in a SignPicture.
    [[nodiscard]] static id<MTLTexture> layers(id<MTLDevice> device, std::size_t count,
                                               std::size_t side, std::size_t sizes,
                                               const std::uint8_t* pixels);
};

}  // namespace vw::client
