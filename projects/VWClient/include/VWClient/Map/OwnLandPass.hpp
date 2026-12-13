#pragma once

#include <VWClient/Map/MapShaderTypes.h>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Land/OwnArea.hpp>

#import <Metal/Metal.h>

#include <span>

namespace vw::client {

/// Colours the land of the player, and that of their groups, in a picture of land from
/// above. What would be too small to see becomes a dot.
class OwnLandPass {
public:
    explicit OwnLandPass(id<MTLLibrary> library);

    /// The encoder must draw into MapPictures::kFormat, `pixels` wide, and have the land
    /// in it already. `middle` is the middle of the sheet.
    void encode(id<MTLRenderCommandEncoder> encoder, std::span<const land::OwnArea> areas,
                const VWMapSheet& sheet, const wire::WorldPosition& middle, float pixels) const;

private:
    id<MTLRenderPipelineState> pipeline_;
};

}  // namespace vw::client
