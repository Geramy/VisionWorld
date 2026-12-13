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
/// one thread while another one draws.
class PictureLibrary {
public:
    /// `folder` holds .ktx files as tools/avatar/packing/textures.py writes them.
    PictureLibrary(id<MTLDevice> device, NSURL* folder);

    /// Where the picture will be. Its shelf is VWPeopleNoPicture when there is no such file,
    /// or none that fits.
    [[nodiscard]] VWPersonPicture add(const std::string& name);
    /// The same for one that is already there, under a name that no other picture has.
    [[nodiscard]] VWPersonPicture add(const std::string& name, id<MTLTexture> picture);
    /// Its shelf is VWPeopleNoPicture when none was added under that name.
    [[nodiscard]] VWPersonPicture find(const std::string& name) const;
    /// Whether there is a shelf for such a picture.
    [[nodiscard]] static bool fits(id<MTLTexture> picture);
    /// How many points wide it is.
    [[nodiscard]] static NSUInteger side_of(const VWPersonPicture& picture);
    /// Shows all that was added since, and waits until it is there.
    void publish();
    /// Gives the place of this picture to one that is added later. Any thread may call it when
    /// nobody is drawn with the picture any more.
    void remove(const std::string& name);

    void bind(id<MTLRenderCommandEncoder> encoder) const;
    void bind(id<MTLComputeCommandEncoder> encoder) const;

private:
    using Shelves = std::array<id<MTLTexture>, VWPeoplePictureShelves>;

    [[nodiscard]] VWPersonPicture put(id<MTLTexture> picture);
    [[nodiscard]] Shelves shown() const;
    void take_removed();

    struct Waiting {
        id<MTLTexture> picture;
        NSUInteger layer;
    };

    id<MTLDevice> device_;
    id<MTLCommandQueue> queue_;
    MTKTextureLoader* loader_;
    NSURL* folder_;
    std::map<std::string, VWPersonPicture> known_;
    /// Only until they are published, by shelf.
    std::array<std::vector<Waiting>, VWPeoplePictureShelves> waiting_;
    /// Layers that were ever used, and those of them that are free again.
    std::array<NSUInteger, VWPeoplePictureShelves> counts_{};
    std::array<std::vector<NSUInteger>, VWPeoplePictureShelves> free_;
    mutable std::mutex mutex_;
    /// With free layers at the end, so that not every new picture copies all others.
    Shelves shelves_{};
    std::vector<std::string> removed_;
};

}  // namespace vw::client
