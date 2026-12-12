#pragma once

#include <VWClient/Map/MapMoment.hpp>
#include <VWClient/Map/MapShaderTypes.h>
#include <VWClient/Render/TerrainPass.hpp>
#include <VWClientCore/Map/MapLens.hpp>

#import <Metal/Metal.h>

namespace vw::client {

/// Draws the land from above into a picture. It uses the very points that are drawn
/// around the player, so the map shows the land they stand on.
class MapSheetPass {
public:
    explicit MapSheetPass(id<MTLDevice> device);

    void draw(id<MTLCommandBuffer> commands, const MapMoment& moment,
              const TerrainPass& land, const MapLens::Place& middle) const;

    /// Transparent where there is no land. The colours are multiplied with that.
    [[nodiscard]] id<MTLTexture> picture() const { return picture_; }

private:
    id<MTLRenderPipelineState> pipeline_;
    id<MTLTexture> picture_;
};

}  // namespace vw::client
