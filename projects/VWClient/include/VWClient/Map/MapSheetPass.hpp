#pragma once

#include <VWClient/Land/PlacedPatch.hpp>
#include <VWClient/Map/MapMoment.hpp>
#include <VWClient/Map/MapShaderTypes.h>
#include <VWClient/Map/OwnLandPass.hpp>
#include <VWClient/Render/TerrainPass.hpp>
#include <VWClientCore/Map/MapLens.hpp>

#import <Metal/Metal.h>

#include <span>

namespace vw::client {

/// Draws the land from above into a picture. It uses the very points that are drawn
/// around the player, so the map shows the land they stand on.
class MapSheetPass {
public:
    explicit MapSheetPass(id<MTLLibrary> library);

    /// `built_in` is drawn while there is no land from the server.
    void draw(id<MTLCommandBuffer> commands, const MapMoment& moment,
              const TerrainPass& built_in, const MapLens::Place& middle) const;

    /// The same land on any sheet. The encoder must draw into MapPictures::kFormat.
    void encode_land(id<MTLRenderCommandEncoder> encoder, const MapMoment& moment,
                     const TerrainPass& built_in, const VWMapSheet& sheet) const;

    /// Colours the land of the player on it. `pixels` is the width of the picture.
    void encode_own_land(id<MTLRenderCommandEncoder> encoder, const MapMoment& moment,
                         const VWMapSheet& sheet, float pixels) const;

    /// Transparent where no land has arrived. The colours are multiplied with that.
    [[nodiscard]] id<MTLTexture> picture() const { return picture_; }

private:
    void draw_chunks(id<MTLRenderCommandEncoder> encoder, std::span<const PlacedPatch> land,
                     const VWMapSheet& sheet) const;

    id<MTLRenderPipelineState> land_pipeline_;
    id<MTLRenderPipelineState> built_in_pipeline_;
    OwnLandPass own_land_;
    id<MTLTexture> picture_;
    id<MTLBuffer> triangles_;
    NSUInteger index_count_;
};

}  // namespace vw::client
