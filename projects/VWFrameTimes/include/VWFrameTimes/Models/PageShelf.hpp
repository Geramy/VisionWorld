#pragma once

#import <Metal/Metal.h>

#include <cstddef>
#include <vector>

namespace vw::frame_times {

/// So many pages of noise in one size, in the way that the app keeps them. It takes the place of
/// what a PictureLibrary holds for pages of 128 pixels.
class PageShelf {
public:
    PageShelf(id<MTLCommandQueue> queue, std::size_t side, std::size_t pages, bool has_slopes);

    /// After that of the library.
    void bind(id<MTLRenderCommandEncoder> encoder) const;
    [[nodiscard]] std::size_t bytes() const;

private:
    id<MTLTexture> colors_ = nil;
    id<MTLTexture> slopes_ = nil;
};

}  // namespace vw::frame_times
