#pragma once

#include <VWClient/Map/MapShaderTypes.h>
#include <VWClientCore/Map/LandSurvey.hpp>
#include <VWClientCore/Map/MapView.hpp>

#import <Metal/Metal.h>

#include <map>

namespace vw::client {

/// Draws the overview of far land from above, every tile as one square.
class OverviewPass {
public:
    explicit OverviewPass(id<MTLLibrary> library);

    /// Puts new tiles into the memory of the graphics chip and lets go of old ones.
    void load(const LandSurvey::Tiles& tiles);

    /// The encoder must draw into MapPictures::kFormat. The middle of the sheet is the
    /// middle of the view.
    void encode(id<MTLRenderCommandEncoder> encoder, const MapView& view,
                const VWMapSheet& sheet) const;

    void forget_all() { loaded_.clear(); }

private:
    struct Loaded {
        std::uint32_t version;
        id<MTLTexture> heights;
    };

    [[nodiscard]] id<MTLTexture> upload(const OverviewTile& tile) const;

    id<MTLDevice> device_;
    id<MTLRenderPipelineState> pipeline_;
    /// Coarse tiles come after fine ones here, but are drawn first.
    std::map<globe::PieceId, Loaded> loaded_;
};

}  // namespace vw::client
