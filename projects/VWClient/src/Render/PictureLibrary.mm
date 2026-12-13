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

/// The first `count` layers with all their sizes.
void copy(id<MTLBlitCommandEncoder> encoder, id<MTLTexture> from, NSUInteger count, id<MTLTexture> to,
          NSUInteger first) {
    [encoder copyFromTexture:from
                 sourceSlice:0
                 sourceLevel:0
                   toTexture:to
            destinationSlice:first
            destinationLevel:0
                  sliceCount:count
                  levelCount:from.mipmapLevelCount];
}

}  // namespace

PictureLibrary::PictureLibrary(id<MTLDevice> device, NSURL* folder)
    : device_(device),
      queue_([device newCommandQueue]),
      loader_([[MTKTextureLoader alloc] initWithDevice:device]),
      folder_(folder) {}

VWPersonPicture PictureLibrary::add(const std::string& name) {
    if (const auto known = known_.find(name); known != known_.end()) {
        return known->second;
    }
    NSURL* file = [folder_ URLByAppendingPathComponent:[@(name.c_str()) stringByAppendingPathExtension:@"ktx"]];
    return add(name,
               [loader_ newTextureWithContentsOfURL:file
                                            options:@{MTKTextureLoaderOptionTextureStorageMode : @(MTLStorageModePrivate)}
                                              error:nil]);
}

VWPersonPicture PictureLibrary::add(const std::string& name, id<MTLTexture> picture) {
    const auto known = known_.find(name);
    return known != known_.end() ? known->second : known_.emplace(name, put(picture)).first->second;
}

VWPersonPicture PictureLibrary::find(const std::string& name) const {
    const auto known = known_.find(name);
    return known != known_.end() ? known->second : kNone;
}

VWPersonPicture PictureLibrary::put(id<MTLTexture> picture) {
    const auto shelf = std::ranges::find_if(kShelves, [&](const Shelf& one) { return fits(picture, one); });
    if (picture == nil || shelf == kShelves.end()) {
        return kNone;
    }
    const auto number = static_cast<std::size_t>(shelf - kShelves.begin());
    const auto layer = counts_[number] + waiting_[number].size();
    if (layer == kMaxLayers) {
        return kNone;
    }
    waiting_[number].push_back(picture);
    return {static_cast<unsigned short>(number), static_cast<unsigned short>(layer)};
}

void PictureLibrary::publish() {
    auto shelves = shown();
    id<MTLCommandBuffer> commands = [queue_ commandBuffer];
    id<MTLBlitCommandEncoder> encoder = [commands blitCommandEncoder];
    for (std::size_t number = 0; number < kShelves.size(); ++number) {
        const auto count = counts_[number] + waiting_[number].size();
        id<MTLTexture> old = shelves[number];
        if (count > old.arrayLength) {
            const auto roomy = old == nil ? count : std::max<NSUInteger>(count, old.arrayLength * 3 / 2);
            shelves[number] = make_shelf(device_, kShelves[number], std::min(roomy, kMaxLayers));
            if (old != nil) {
                copy(encoder, old, counts_[number], shelves[number], 0);
            }
        }
        for (id<MTLTexture> picture : waiting_[number]) {
            copy(encoder, picture, 1, shelves[number], counts_[number]++);
        }
        waiting_[number].clear();
    }
    [encoder endEncoding];
    [commands commit];
    [commands waitUntilCompleted];
    const std::lock_guard lock{mutex_};
    shelves_ = shelves;
}

PictureLibrary::Shelves PictureLibrary::shown() const {
    const std::lock_guard lock{mutex_};
    return shelves_;
}

void PictureLibrary::bind(id<MTLRenderCommandEncoder> encoder) const {
    const auto shelves = shown();
    [encoder setFragmentTextures:shelves.data() withRange:NSMakeRange(VWTextureIndexPeople, shelves.size())];
    [encoder setVertexTextures:shelves.data() withRange:NSMakeRange(VWTextureIndexPeople, shelves.size())];
}

void PictureLibrary::bind(id<MTLComputeCommandEncoder> encoder) const {
    [encoder setTextures:shown().data() withRange:NSMakeRange(VWTextureIndexPeople, kShelves.size())];
}

}  // namespace vw::client
