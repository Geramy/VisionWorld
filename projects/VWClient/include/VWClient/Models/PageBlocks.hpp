#pragma once

#include <VWScanCore/Pack/Pixels.hpp>
#include <VWShared/Core/Bytes.hpp>

#import <Metal/Metal.h>

#include <cstdint>
#include <vector>

namespace vw::client {

/// A page of pictures as the graphics chip reads it: blocks of ASTC 8x8 of the page and of all
/// its halved sizes. They are the file that scan::ModelFile names by its content.
class PageBlocks {
public:
    /// Takes about 0.1 s of a processor for a page of 1024. Empty when the system refuses.
    [[nodiscard]] static ByteBuffer packed(const std::vector<scan::Pixels>& sizes);

    /// For PictureLibrary. Null when the bytes are not as many as the side needs.
    [[nodiscard]] static id<MTLTexture> texture(id<MTLDevice> device, ByteView blocks, std::uint32_t side,
                                                bool is_color);
};

}  // namespace vw::client
