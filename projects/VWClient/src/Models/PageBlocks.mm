#include <VWClient/Models/PageBlocks.hpp>

#include <VWScanCore/Pack/ModelFile.hpp>

#include <AppleTextureEncoder.h>

#include <bit>
#include <cstdlib>
#include <memory>

namespace vw::client {
namespace {

constexpr std::size_t kBlock = 8;
constexpr std::size_t kBlockBytes = 16;
/// With several threads the same page gives other blocks each time, and so another name.
constexpr auto kAlike = at_flags_disable_multithreading;

std::size_t row_bytes(std::size_t side) {
    return (side + kBlock - 1) / kBlock * kBlockBytes;
}

std::size_t size_bytes(std::size_t side) {
    return row_bytes(side) * ((side + kBlock - 1) / kBlock);
}

struct Free {
    void operator()(void* memory) const { std::free(memory); }
};

}  // namespace

ByteBuffer PageBlocks::packed(const std::vector<scan::Pixels>& sizes) {
    at_encoder_t encoder =
        at_encoder_create(at_texel_format_rgba8_unorm, at_alpha_not_premultiplied, at_block_format_astc_8x8_ldr,
                          at_alpha_not_premultiplied, nullptr);
    ByteBuffer file;
    for (const auto& size : sizes) {
        const auto bytes = size_bytes(size.width);
        // The encoder wants its blocks to begin at a multiple of 16.
        const std::unique_ptr<void, Free> blocks{std::aligned_alloc(kBlockBytes, bytes)};
        const at_texel_region_t from{.texels = const_cast<std::uint8_t*>(size.points.front().data()),
                                     .validSize = {size.width, size.height, 1},
                                     .rowBytes = size.width * sizeof(size.points.front()),
                                     .sliceBytes = size.points.size() * sizeof(size.points.front())};
        const at_block_buffer_t to{.blocks = blocks.get(), .rowBytes = row_bytes(size.width), .sliceBytes = bytes};
        if (encoder == nil || at_encoder_compress_texels(encoder, &from, &to, 0.0F, kAlike) < 0) {
            return {};
        }
        const auto* made = static_cast<const std::byte*>(blocks.get());
        file.insert(file.end(), made, made + bytes);
    }
    return file;
}

id<MTLTexture> PageBlocks::texture(id<MTLDevice> device, ByteView blocks, std::uint32_t side, bool is_color) {
    if (blocks.size() != scan::ModelFile::page_bytes(side)) {
        return nil;
    }
    MTLTextureDescriptor* descriptor = [MTLTextureDescriptor
        texture2DDescriptorWithPixelFormat:is_color ? MTLPixelFormatASTC_8x8_sRGB : MTLPixelFormatASTC_8x8_LDR
                                     width:side
                                    height:side
                                 mipmapped:YES];
    descriptor.usage = MTLTextureUsageShaderRead;
    id<MTLTexture> made = [device newTextureWithDescriptor:descriptor];
    std::size_t first = 0;
    for (NSUInteger level = 0; level < static_cast<NSUInteger>(std::bit_width(side)); ++level) {
        const auto here = side >> level;
        [made replaceRegion:MTLRegionMake2D(0, 0, here, here)
                mipmapLevel:level
                  withBytes:blocks.data() + first
                bytesPerRow:row_bytes(here)];
        first += size_bytes(here);
    }
    return made;
}

}  // namespace vw::client
