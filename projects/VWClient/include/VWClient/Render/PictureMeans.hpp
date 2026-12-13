#pragma once

#include <VWClient/Render/PeopleShaderTypes.h>
#include <VWShared/Avatar/Vector3.hpp>

#import <Metal/Metal.h>

#include <span>
#include <vector>

namespace vw::client {

/// How much light each picture of a library gives back on average, so that it can be dyed
/// into a color that somebody chose. The graphics chip says it, as only it can read them.
class PictureMeans {
public:
    /// Waits until they are known. `shelves` are those of a PictureLibrary.
    PictureMeans(id<MTLDevice> device, id<MTLLibrary> library, std::span<const id<MTLTexture>> shelves);

    /// White for no picture.
    [[nodiscard]] avatar::Vector3 of(const VWPersonPicture& picture) const;

private:
    std::vector<std::vector<simd_float4>> means_;
};

}  // namespace vw::client
