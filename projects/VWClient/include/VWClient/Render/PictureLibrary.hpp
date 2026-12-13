#pragma once

#include <VWClient/Render/PeopleShaderTypes.h>

#import <Metal/Metal.h>
#import <MetalKit/MetalKit.h>

#include <array>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace vw::client {

/// The pictures of all people, their clothes and placed things, each stored once. Those of one
/// kind and size share a texture with many layers, so any number of them can be seen together:
/// the graphics chip only has places for a few textures. Pictures may be added and published by
/// other threads while one draws.
class PictureLibrary {
public:
    static constexpr NSUInteger kFinest = 2048;
#if TARGET_OS_OSX || TARGET_OS_VISION
    static constexpr NSUInteger kUsual = kFinest;
#else
    static constexpr NSUInteger kUsual = 1024;
#endif
    struct Source {
        /// Holds .ktx files as tools/avatar/packing/textures.py writes them.
        NSURL* folder;
        /// Nothing with a longer side is kept in memory: 256, 512, 1024 or 2048. Those of 2048
        /// take the place of slopes of 128.
        NSUInteger largest = kUsual;
        /// For the shelf of people: false leaves clothes that nobody wears on the disk until somebody
        /// near puts them on; see ClothesSet.
        bool brings_all_clothes = true;

        [[nodiscard]] bool operator==(const Source& other) const {
            return [folder isEqual:other.folder] && largest == other.largest &&
                   brings_all_clothes == other.brings_all_clothes;
        }
    };
    PictureLibrary(id<MTLDevice> device, const Source& source);

    /// Where the picture will be. Its shelf is VWPeopleNoPicture when there is no such file,
    /// or none that fits.
    [[nodiscard]] VWPersonPicture add(const std::string& name);
    /// The same for one that is already there, under a name that no other picture has.
    [[nodiscard]] VWPersonPicture add(const std::string& name, id<MTLTexture> picture);
    /// Its shelf is VWPeopleNoPicture when none was added under that name.
    [[nodiscard]] VWPersonPicture find(const std::string& name) const;
    /// How many points wide it is.
    [[nodiscard]] NSUInteger side_of(const VWPersonPicture& picture) const;
    /// Shows all that was added since, and waits until it is there.
    void publish();
    /// Gives the place of this picture to one that is added later. Any thread may call it when
    /// nobody is drawn with the picture any more.
    void remove(const std::string& name);

    void bind(id<MTLRenderCommandEncoder> encoder) const;
    void bind(id<MTLComputeCommandEncoder> encoder) const;

private:
    using Shelves = std::array<id<MTLTexture>, VWPeoplePictureShelves>;

    /// A picture with all its sizes, and one size more if that comes from a file of its own.
    struct Loaded {
        id<MTLTexture> picture;
        id<MTLTexture> finest = nil;
    };

    [[nodiscard]] id<MTLTexture> load(const std::string& file) const;
    [[nodiscard]] id<MTLTexture> finest_of(const std::string& name, id<MTLTexture> picture) const;
    [[nodiscard]] VWPersonPicture put(const Loaded& loaded);
    [[nodiscard]] Shelves shown() const;
    void take_removed();

    struct Waiting {
        Loaded loaded;
        NSUInteger layer;
    };

    id<MTLDevice> device_;
    id<MTLCommandQueue> queue_;
    MTKTextureLoader* loader_;
    Source source_;
    std::map<std::string, VWPersonPicture> known_;
    /// Only until they are published, by shelf.
    std::array<std::vector<Waiting>, VWPeoplePictureShelves> waiting_;
    /// Layers up to the last one that is used, and those of them that are free again.
    std::array<NSUInteger, VWPeoplePictureShelves> counts_{};
    std::array<std::vector<NSUInteger>, VWPeoplePictureShelves> free_;
    /// For those who add, which takes long. Drawing never waits for it.
    mutable std::mutex adding_;
    /// For what drawing needs, too.
    mutable std::mutex mutex_;
    /// With some free layers at the end once it had to grow, so that not every new picture copies all others.
    Shelves shelves_{};
    std::vector<std::string> removed_;
};

}  // namespace vw::client
