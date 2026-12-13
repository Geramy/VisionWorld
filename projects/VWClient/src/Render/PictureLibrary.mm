#include <VWClient/Render/PictureLibrary.hpp>

#include <algorithm>
#include <bit>

namespace vw::client {
namespace {

struct Shelf {
    MTLPixelFormat format;
    NSUInteger side;
};

using Kinds = std::array<Shelf, VWPeoplePictureShelves>;
/// Colors, then slopes, in all sizes that tools/avatar/packing/textures.py makes.
constexpr Kinds kShelves{{{MTLPixelFormatASTC_8x8_sRGB, 1024},
                         {MTLPixelFormatASTC_8x8_sRGB, 512},
                         {MTLPixelFormatASTC_8x8_sRGB, 256},
                         {MTLPixelFormatASTC_8x8_sRGB, 128},
                         {MTLPixelFormatASTC_8x8_LDR, 1024},
                         {MTLPixelFormatASTC_8x8_LDR, 512},
                         {MTLPixelFormatASTC_8x8_LDR, 256},
                         {MTLPixelFormatASTC_8x8_LDR, 128}}};
/// After the name of a picture: a file with only a size of 2048, for colors whose source has it.
constexpr const char* kFineMark = "-2048";
constexpr NSUInteger kMaxLayers = 2048;
/// Free layers of 1024 points when there are too few; more of smaller pictures, as they take less.
constexpr NSUInteger kSpareLayers = 4;
constexpr VWPersonPicture kNone{VWPeopleNoPicture, 0};

Kinds kinds_for(NSUInteger largest) {
    auto kinds = kShelves;
    if (largest >= PictureLibrary::kFinest) {
        kinds.back() = {MTLPixelFormatASTC_8x8_sRGB, PictureLibrary::kFinest};
    }
    return kinds;
}

/// The number of shelves if there is none.
std::size_t shelf_for(const Kinds& kinds, MTLPixelFormat format, NSUInteger side) {
    const auto shelf =
        std::ranges::find_if(kinds, [&](const Shelf& one) { return one.format == format && one.side == side; });
    return static_cast<std::size_t>(shelf - kinds.begin());
}

bool is_square(id<MTLTexture> picture) {
    return picture.width == picture.height && picture.textureType == MTLTextureType2D;
}

/// With all sizes down to a single pixel: 11 for 1024.
bool is_whole(id<MTLTexture> picture) {
    return is_square(picture) && picture.mipmapLevelCount == static_cast<NSUInteger>(std::bit_width(picture.width));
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
    id<MTLTexture> made = [device newTextureWithDescriptor:descriptor];
    made.label = [NSString stringWithFormat:@"People: %lu pictures of %lu", layers, shelf.side];
    return made;
}

/// The first `count` layers, each size to the same size. Sizes that `to` does not have are left out.
void copy(id<MTLBlitCommandEncoder> encoder, id<MTLTexture> from, NSUInteger count, id<MTLTexture> to,
          NSUInteger first) {
    const auto side = std::min(from.width, to.width);
    const auto left_out = static_cast<NSUInteger>(std::bit_width(from.width / side)) - 1;
    [encoder copyFromTexture:from
                 sourceSlice:0
                 sourceLevel:left_out
                   toTexture:to
            destinationSlice:first
            destinationLevel:static_cast<NSUInteger>(std::bit_width(to.width / side)) - 1
                  sliceCount:count
                  levelCount:from.mipmapLevelCount - left_out];
}

}  // namespace

PictureLibrary::PictureLibrary(id<MTLDevice> device, const Source& source)
    : device_(device),
      queue_([device newCommandQueue]),
      loader_([[MTKTextureLoader alloc] initWithDevice:device]),
      source_(source) {}

id<MTLTexture> PictureLibrary::load(const std::string& file) const {
    return [loader_ newTextureWithContentsOfURL:[source_.folder URLByAppendingPathComponent:@((file + ".ktx").c_str())]
                                        options:@{MTKTextureLoaderOptionTextureStorageMode : @(MTLStorageModeShared)}
                                          error:nil];
}

id<MTLTexture> PictureLibrary::finest_of(const std::string& name, id<MTLTexture> picture) const {
    const auto format = kinds_for(source_.largest).back().format;
    if (source_.largest < kFinest || picture.width * 2 != kFinest || picture.pixelFormat != format) {
        return nil;
    }
    id<MTLTexture> finest = load(name + kFineMark);
    const bool fits = is_square(finest) && finest.width == kFinest && finest.mipmapLevelCount == 1 &&
                      finest.pixelFormat == format;
    return fits ? finest : nil;
}

VWPersonPicture PictureLibrary::add(const std::string& name) {
    const std::lock_guard adding{adding_};
    if (const auto known = known_.find(name); known != known_.end()) {
        return known->second;
    }
    id<MTLTexture> picture = load(name);
    return known_.emplace(name, put({picture, finest_of(name, picture)})).first->second;
}

VWPersonPicture PictureLibrary::add(const std::string& name, id<MTLTexture> picture) {
    const std::lock_guard adding{adding_};
    const auto known = known_.find(name);
    return known != known_.end() ? known->second : known_.emplace(name, put({picture})).first->second;
}

VWPersonPicture PictureLibrary::find(const std::string& name) const {
    const std::lock_guard adding{adding_};
    const auto known = known_.find(name);
    return known != known_.end() ? known->second : kNone;
}

VWPersonPicture PictureLibrary::put(const Loaded& loaded) {
    if (loaded.picture == nil || !is_whole(loaded.picture)) {
        return kNone;
    }
    const auto side = std::min(source_.largest, loaded.finest != nil ? kFinest : loaded.picture.width);
    const auto number = shelf_for(kinds_for(source_.largest), loaded.picture.pixelFormat, side);
    if (number == kShelves.size()) {
        return kNone;
    }
    take_removed();
    auto& free = free_[number];
    if (free.empty() && counts_[number] == kMaxLayers) {
        return kNone;
    }
    // The lowest one, so that the last ones may go.
    const auto lowest = std::ranges::min_element(free);
    const auto layer = free.empty() ? counts_[number]++ : *lowest;
    if (!free.empty()) {
        free.erase(lowest);
    }
    waiting_[number].push_back({loaded, layer});
    return {static_cast<unsigned short>(number), static_cast<unsigned short>(layer)};
}

NSUInteger PictureLibrary::side_of(const VWPersonPicture& picture) const {
    return kinds_for(source_.largest)[picture.shelf].side;
}

void PictureLibrary::publish() {
    const std::lock_guard adding{adding_};
    take_removed();
    auto shelves = shown();
    const auto kinds = kinds_for(source_.largest);
    // Otherwise the device keeps all these pictures until it needs the place of these commands again.
    id<MTLCommandBuffer> commands = [queue_ commandBufferWithUnretainedReferences];
    id<MTLBlitCommandEncoder> encoder = [commands blitCommandEncoder];
    for (std::size_t number = 0; number < kShelves.size(); ++number) {
        const auto count = counts_[number];
        id<MTLTexture> old = shelves[number];
        const auto spare = std::max(kSpareLayers * 1024 / kinds[number].side, count / 16);
        const bool is_too_large = old.arrayLength > count + 2 * spare || (count == 0 && old != nil);
        if (count > old.arrayLength || is_too_large) {
            const auto roomy = old == nil ? count : count + spare;
            shelves[number] = count == 0 ? nil : make_shelf(device_, kinds[number], std::min(roomy, kMaxLayers));
            if (old != nil && count > 0) {
                copy(encoder, old, std::min(old.arrayLength, count), shelves[number], 0);
            }
        }
        for (const auto& [loaded, layer] : waiting_[number]) {
            copy(encoder, loaded.picture, 1, shelves[number], layer);
            if (loaded.finest != nil) {
                copy(encoder, loaded.finest, 1, shelves[number], layer);
            }
        }
    }
    [encoder endEncoding];
    [commands commit];
    [commands waitUntilCompleted];
    for (auto& waiting : waiting_) {
        waiting.clear();
    }
    const std::lock_guard lock{mutex_};
    shelves_ = shelves;
}

void PictureLibrary::remove(const std::string& name) {
    const std::lock_guard lock{mutex_};
    removed_.push_back(name);
}

void PictureLibrary::take_removed() {
    std::vector<std::string> names;
    {
        const std::lock_guard lock{mutex_};
        names.swap(removed_);
    }
    for (const auto& name : names) {
        const auto known = known_.find(name);
        if (known != known_.end()) {
            if (const auto [shelf, layer] = known->second; shelf != VWPeopleNoPicture) {
                free_[shelf].push_back(layer);
                std::erase_if(waiting_[shelf], [&](const Waiting& one) { return one.layer == layer; });
            }
            known_.erase(known);
        }
    }
    for (std::size_t number = 0; number < free_.size(); ++number) {
        auto& free = free_[number];
        std::ranges::sort(free);
        while (!free.empty() && free.back() + 1 == counts_[number]) {
            free.pop_back();
            --counts_[number];
        }
    }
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
