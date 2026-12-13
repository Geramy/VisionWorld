#include <VWClient/Render/PictureLibrary.hpp>

#include <algorithm>
#include <bit>

namespace vw::client {
namespace {

struct Shelf {
    MTLPixelFormat format;
    NSUInteger side;
};

/// Colors, then slopes, in all sizes that tools/avatar/packing/textures.py makes.
constexpr std::array<Shelf, VWPeoplePictureShelves> kShelves{{{MTLPixelFormatASTC_8x8_sRGB, 1024},
                                                              {MTLPixelFormatASTC_8x8_sRGB, 512},
                                                              {MTLPixelFormatASTC_8x8_sRGB, 256},
                                                              {MTLPixelFormatASTC_8x8_sRGB, 128},
                                                              {MTLPixelFormatASTC_8x8_LDR, 1024},
                                                              {MTLPixelFormatASTC_8x8_LDR, 512},
                                                              {MTLPixelFormatASTC_8x8_LDR, 256},
                                                              {MTLPixelFormatASTC_8x8_LDR, 128}}};
constexpr NSUInteger kMaxLayers = 2048;
constexpr VWPersonPicture kNone{VWPeopleNoPicture, 0};

bool fits(id<MTLTexture> picture, const Shelf& shelf) {
    // All sizes down to a single pixel: 11 for 1024.
    const auto steps = static_cast<NSUInteger>(std::bit_width(shelf.side));
    return picture.pixelFormat == shelf.format && picture.width == shelf.side && picture.height == shelf.side &&
           picture.textureType == MTLTextureType2D && picture.mipmapLevelCount == steps;
}

id<MTLTexture> make_shelf(id<MTLDevice> device, const Shelf& shelf, NSUInteger layers) {
    MTLTextureDescriptor* descriptor =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:shelf.format
                                                           width:shelf.side
                                                          height:shelf.side
                                                       mipmapped:YES];
    descriptor.textureType = MTLTextureType2DArray;
    descriptor.arrayLength = layers;
    descriptor.storageMode = MTLStorageModePrivate;
    descriptor.usage = MTLTextureUsageShaderRead;
    return [device newTextureWithDescriptor:descriptor];
}

}  // namespace

PictureLibrary::PictureLibrary(id<MTLDevice> device, NSURL* folder)
    : device_(device), loader_([[MTKTextureLoader alloc] initWithDevice:device]), folder_(folder) {}

VWPersonPicture PictureLibrary::add(const std::string& name) {
    const auto known = known_.find(name);
    return known != known_.end() ? known->second : known_.emplace(name, read(name)).first->second;
}

VWPersonPicture PictureLibrary::read(const std::string& name) {
    NSURL* file = [folder_ URLByAppendingPathComponent:[@(name.c_str()) stringByAppendingPathExtension:@"ktx"]];
    id<MTLTexture> picture =
        [loader_ newTextureWithContentsOfURL:file
                                     options:@{MTKTextureLoaderOptionTextureStorageMode : @(MTLStorageModePrivate)}
                                       error:nil];
    const auto shelf = std::ranges::find_if(kShelves, [&](const Shelf& one) { return fits(picture, one); });
    if (picture == nil || shelf == kShelves.end()) {
        return kNone;
    }
    const auto number = static_cast<std::size_t>(shelf - kShelves.begin());
    auto& pictures = single_[number];
    if (pictures.size() == kMaxLayers) {
        return kNone;
    }
    pictures.push_back(picture);
    return {static_cast<unsigned short>(number), static_cast<unsigned short>(pictures.size() - 1)};
}

void PictureLibrary::close() {
    id<MTLCommandBuffer> commands = [[device_ newCommandQueue] commandBuffer];
    id<MTLBlitCommandEncoder> encoder = [commands blitCommandEncoder];
    for (std::size_t number = 0; number < kShelves.size(); ++number) {
        const auto& pictures = single_[number];
        if (pictures.empty()) {
            continue;
        }
        shelves_[number] = make_shelf(device_, kShelves[number], pictures.size());
        for (std::size_t layer = 0; layer < pictures.size(); ++layer) {
            [encoder copyFromTexture:pictures[layer]
                         sourceSlice:0
                         sourceLevel:0
                           toTexture:shelves_[number]
                    destinationSlice:layer
                    destinationLevel:0
                          sliceCount:1
                          levelCount:pictures[layer].mipmapLevelCount];
        }
    }
    [encoder endEncoding];
    [commands commit];
    [commands waitUntilCompleted];
    single_ = {};
}

void PictureLibrary::bind(id<MTLRenderCommandEncoder> encoder) const {
    [encoder setFragmentTextures:shelves_.data() withRange:NSMakeRange(VWTextureIndexPeople, shelves_.size())];
}

void PictureLibrary::bind(id<MTLComputeCommandEncoder> encoder) const {
    [encoder setTextures:shelves_.data() withRange:NSMakeRange(VWTextureIndexPeople, shelves_.size())];
}

}  // namespace vw::client
