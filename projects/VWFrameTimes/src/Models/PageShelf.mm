#include <VWFrameTimes/Models/PageShelf.hpp>

#include <VWClient/Models/PageBlocks.hpp>
#include <VWClient/Render/PeopleShaderTypes.h>

#include <bit>
#include <random>

namespace vw::frame_times {
namespace {

/// Where PictureLibrary keeps pictures of 128 pixels.
constexpr NSUInteger kColors = 3;
constexpr NSUInteger kSlopes = 7;

/// Nothing is harder to keep at hand than noise. Half of it is holes.
std::vector<scan::Pixels> noise(std::uint32_t side) {
    std::minstd_rand random{side};
    std::vector<scan::Pixels> sizes;
    for (auto here = side; here > 0; here /= 2) {
        auto& size = sizes.emplace_back(scan::Pixels{.width = here, .height = here, .points = {}});
        for (std::size_t i = 0; i < std::size_t{here} * here; ++i) {
            const auto value = random();
            size.points.push_back({static_cast<std::uint8_t>(value >> 8U), static_cast<std::uint8_t>(value >> 16U),
                                   static_cast<std::uint8_t>(value >> 4U),
                                   (((i % here) / 32 + i / here / 32) % 2) == 0 ? std::uint8_t{255} : std::uint8_t{0}});
        }
    }
    return sizes;
}

id<MTLTexture> make(id<MTLCommandQueue> queue, std::size_t side, std::size_t pages, bool is_color) {
    const auto blocks = client::PageBlocks::packed(noise(static_cast<std::uint32_t>(side)));
    id<MTLTexture> page = client::PageBlocks::texture(queue.device, blocks, static_cast<std::uint32_t>(side), is_color);
    MTLTextureDescriptor* descriptor = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:page.pixelFormat
                                                                                          width:side
                                                                                         height:side
                                                                                      mipmapped:YES];
    descriptor.textureType = MTLTextureType2DArray;
    descriptor.arrayLength = pages;
    descriptor.storageMode = MTLStorageModePrivate;
    id<MTLTexture> shelf = [queue.device newTextureWithDescriptor:descriptor];
    id<MTLCommandBuffer> commands = [queue commandBuffer];
    id<MTLBlitCommandEncoder> copy = [commands blitCommandEncoder];
    for (NSUInteger layer = 0; layer < pages; ++layer) {
        [copy copyFromTexture:page
                  sourceSlice:0
                  sourceLevel:0
                    toTexture:shelf
             destinationSlice:layer
             destinationLevel:0
                   sliceCount:1
                   levelCount:page.mipmapLevelCount];
    }
    [copy endEncoding];
    [commands commit];
    [commands waitUntilCompleted];
    return shelf;
}

}  // namespace

PageShelf::PageShelf(id<MTLCommandQueue> queue, std::size_t side, std::size_t pages, bool has_slopes) {
    if (pages > 0) {
        colors_ = make(queue, side, pages, true);
    }
    if (pages > 0 && has_slopes) {
        slopes_ = make(queue, side, pages, false);
    }
}

void PageShelf::bind(id<MTLRenderCommandEncoder> encoder) const {
    if (colors_ != nil) {
        [encoder setFragmentTexture:colors_ atIndex:VWTextureIndexPeople + kColors];
    }
    if (slopes_ != nil) {
        [encoder setFragmentTexture:slopes_ atIndex:VWTextureIndexPeople + kSlopes];
    }
}

std::size_t PageShelf::bytes() const {
    return colors_.allocatedSize + slopes_.allocatedSize;
}

}  // namespace vw::frame_times
