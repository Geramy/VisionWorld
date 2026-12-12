#pragma once

#include <VWClient/Map/MapMoment.hpp>
#include <VWClient/Map/MapShaderTypes.h>
#include <VWClient/Map/MapSheetPass.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClientCore/Map/MapMarks.hpp>
#include <VWClientCore/Map/MapSheet.hpp>

#include <span>

namespace vw::client {

/// Draws the small round map at a fixed place in the player's view. Launch with
/// "-ShowMap NO" to hide it. MapLook has its size and place.
class MapPass {
public:
    MapPass(const PipelineFactory& factory, id<MTLDevice> device);

    /// Call before the frame's render pass begins. The land is drawn anew only when
    /// MapSheet asks for it.
    void prepare(id<MTLCommandBuffer> commands, const MapMoment& moment,
                 const TerrainPass& land);

    /// Draws what the last prepare() left, over everything else.
    void encode(id<MTLRenderCommandEncoder> encoder) const;

private:
    [[nodiscard]] float seconds_until(double shown_at);
    void lay_sheet(const MapLens& lens);

    id<MTLRenderPipelineState> disc_pipeline_;
    id<MTLRenderPipelineState> mark_pipeline_;
    id<MTLDepthStencilState> depth_;
    MapSheetPass land_;

    MapSheet sheet_;
    MapMarks marks_;
    bool is_shown_ = false;
    double shown_at_ = 0.0;

    VWMapDisc disc_{};
    std::span<const MapMark> placed_;
};

}  // namespace vw::client
