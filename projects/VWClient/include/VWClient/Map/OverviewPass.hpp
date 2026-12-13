#pragma once

#include <VWClient/Map/MapShaderTypes.h>
#include <VWClientCore/Map/LandSurvey.hpp>
#include <VWClientCore/Map/MapView.hpp>
#include <VWClientCore/Threads/LatestValue.hpp>
#include <VWClientCore/Timing/LastUse.hpp>

#import <Metal/Metal.h>

#include <dispatch/dispatch.h>

#include <map>
#include <memory>

namespace vw::client {

/// Draws the overview of far land from above, every tile as one square.
class OverviewPass {
public:
    explicit OverviewPass(id<MTLLibrary> library);

    /// The tiles from now on.
    void learn(const LandSurvey::Tiles& tiles);

    /// Call once for each picture. While somebody looks at them, all tiles come into the memory of the
    /// graphics chip on another thread, and some time after that they go. Says whether others are there now.
    bool update(bool is_seen, TimePoint now);
    [[nodiscard]] bool is_empty() const { return shown_ == nullptr || shown_->empty(); }

    /// The encoder must draw into MapPictures::kFormat. The middle of the sheet is the
    /// middle of the view.
    void encode(id<MTLRenderCommandEncoder> encoder, const MapView& view,
                const VWMapSheet& sheet) const;

private:
    struct Loaded {
        std::uint32_t version;
        id<MTLTexture> heights;
    };

    /// Coarse tiles come after fine ones here, but are drawn first.
    using Pictures = std::map<globe::PieceId, Loaded>;
    using News = LatestValue<std::shared_ptr<const Pictures>>;

    [[nodiscard]] static id<MTLTexture> upload(id<MTLDevice> device, const OverviewTile& tile);
    [[nodiscard]] static std::shared_ptr<const Pictures> make(id<MTLDevice> device, const LandSurvey::Tiles& tiles,
                                                              const Pictures* known);

    id<MTLDevice> device_;
    id<MTLRenderPipelineState> pipeline_;
    dispatch_queue_t making_;
    /// The thread may still work when this is gone.
    std::shared_ptr<News> news_ = std::make_shared<News>();
    LandSurvey::Tiles tiles_;
    std::shared_ptr<const Pictures> shown_;
    LastUse last_use_;
    bool is_waiting_ = false;
    /// There are other tiles than those in `shown_`.
    bool is_old_ = true;
};

}  // namespace vw::client
