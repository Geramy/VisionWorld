#pragma once

#include <VWClient/Map/MapMoment.hpp>
#include <VWClient/Map/MapShaderTypes.h>
#include <VWClient/Map/MapSheetPass.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClientCore/Map/MapMarks.hpp>
#include <VWClientCore/Map/MapSheet.hpp>
#include <VWClientCore/View/RoundTarget.hpp>

#include <optional>
#include <span>

namespace vw::client {

/// Draws the small round map at a fixed place in the player's view. The player
/// can fold it to a small button. MapLook has its sizes and place, MapSettings what the
/// player chose.
class MapPass {
public:
    MapPass(const PipelineFactory& factory, id<MTLDevice> device);

    /// Call before the frame's render pass begins. The land is drawn anew only when
    /// MapSheet asks for it.
    void prepare(id<MTLCommandBuffer> commands, const MapMoment& moment,
                 const TerrainPass& land);

    /// Draws what the last prepare() left, over everything else.
    void encode(id<MTLRenderCommandEncoder> encoder) const;

    /// The map or its button in the player's room, as last drawn. Empty while hidden.
    [[nodiscard]] const std::optional<RoundTarget>& target() const { return target_; }

private:
    [[nodiscard]] float seconds_until(double shown_at);
    /// The radius now, which changes softly.
    [[nodiscard]] float fold(float seconds);
    void lay_sheet(const MapLens& lens);

    id<MTLRenderPipelineState> disc_pipeline_;
    id<MTLRenderPipelineState> mark_pipeline_;
    id<MTLDepthStencilState> depth_;
    MapSheetPass land_;

    MapSheet sheet_;
    MapMarks marks_;
    std::optional<RoundTarget> target_;
    /// 0 is the map and 1 the button.
    float folded_;
    double shown_at_ = 0.0;

    VWMapDisc disc_{};
    std::span<const MapMark> placed_;
};

}  // namespace vw::client
