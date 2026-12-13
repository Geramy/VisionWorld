#pragma once

#include <VWClient/Render/PeopleShaderTypes.h>

#import <Metal/Metal.h>
#import <MetalKit/MetalKit.h>

#include <array>
#include <map>
#include <span>
#include <string>
#include <vector>

namespace vw::client {

/// The pictures of all people and their clothes, each stored once. Those of one kind and
/// size share a texture with many layers, so any number of them can be worn together: the
/// graphics chip only has places for a few textures.
class PictureLibrary {
public:
    /// `folder` holds .ktx files as tools/avatar/packing/textures.py writes them.
    PictureLibrary(id<MTLDevice> device, NSURL* folder);

    /// Where the picture will be. Its shelf is VWPeopleNoPicture when there is no such file,
    /// or none that fits. Not after close().
    [[nodiscard]] VWPersonPicture add(const std::string& name);
    /// Puts all pictures into their layers, and waits until they are there.
    void close();

    void bind(id<MTLRenderCommandEncoder> encoder) const;
    /// After close(). Nil where no picture is.
    [[nodiscard]] std::span<const id<MTLTexture>> shelves() const { return shelves_; }

private:
    [[nodiscard]] VWPersonPicture read(const std::string& name);

    id<MTLDevice> device_;
    MTKTextureLoader* loader_;
    NSURL* folder_;
    std::map<std::string, VWPersonPicture> known_;
    /// Only until close(), by shelf and layer.
    std::array<std::vector<id<MTLTexture>>, VWPeoplePictureShelves> single_;
    std::array<id<MTLTexture>, VWPeoplePictureShelves> shelves_{};
};

}  // namespace vw::client
