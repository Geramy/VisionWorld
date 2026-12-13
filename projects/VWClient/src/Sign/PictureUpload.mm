#include <VWClient/Sign/PictureUpload.hpp>

#include <algorithm>

namespace vw::client {
namespace {

constexpr std::size_t kBytes = 4;

/// Returns where the next layer's pixels begin.
const std::uint8_t* fill(id<MTLTexture> texture, std::size_t layer, const std::uint8_t* pixels) {
    for (std::size_t size = 0; size < texture.mipmapLevelCount; ++size) {
        const auto width = std::max<std::size_t>(texture.width >> size, 1);
        const auto height = std::max<std::size_t>(texture.height >> size, 1);
        [texture replaceRegion:MTLRegionMake2D(0, 0, width, height)
                   mipmapLevel:size
                         slice:layer
                     withBytes:pixels
                   bytesPerRow:width * kBytes
                 bytesPerImage:0];
        pixels += width * height * kBytes;
    }
    return pixels;
}

MTLTextureDescriptor* describe(std::size_t width, std::size_t height, std::size_t sizes) {
    MTLTextureDescriptor* descriptor =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm_sRGB
                                                           width:width
                                                          height:height
                                                       mipmapped:NO];
    descriptor.mipmapLevelCount = sizes;
    return descriptor;
}

}  // namespace

id<MTLTexture> PictureUpload::sign(id<MTLDevice> device, const SignPicture& picture) {
    id<MTLTexture> texture =
        [device newTextureWithDescriptor:describe(picture.width, picture.height, picture.sizes)];
    texture.label = @"Painted: sign or page";
    fill(texture, 0, picture.pixels.data());
    return texture;
}

id<MTLTexture> PictureUpload::layers(id<MTLDevice> device, std::size_t count, std::size_t side,
                                     std::size_t sizes, const std::uint8_t* pixels) {
    MTLTextureDescriptor* descriptor = describe(side, side, sizes);
    descriptor.textureType = MTLTextureType2DArray;
    descriptor.arrayLength = count;
    id<MTLTexture> texture = [device newTextureWithDescriptor:descriptor];
    texture.label = @"Painted: several";
    for (std::size_t layer = 0; layer < count; ++layer) {
        pixels = fill(texture, layer, pixels);
    }
    return texture;
}

}  // namespace vw::client
