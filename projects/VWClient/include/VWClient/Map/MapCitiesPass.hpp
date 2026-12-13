#pragma once

#include <VWClient/Map/MapShaderTypes.h>
#include <VWClientCore/Map/CityMap.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#import <Metal/Metal.h>

namespace vw::client {

/// Shows in a picture of land from above which cities have land left and which belong to others.
class MapCitiesPass {
public:
    explicit MapCitiesPass(id<MTLLibrary> library);

    /// The encoder must draw into MapPictures::kFormat, `pixels` wide, and have the land
    /// in it already. `middle` is the middle of the sheet.
    void encode(id<MTLRenderCommandEncoder> encoder, const CityMap& cities, const VWMapSheet& sheet,
                const wire::WorldPosition& middle, float pixels) const;

private:
    id<MTLRenderPipelineState> pipeline_;
};

}  // namespace vw::client
