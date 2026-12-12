#pragma once

#include <VWClient/Hud/PlayerHud.hpp>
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

/// Draws the small round map in the player's view, or the button that it folds to.
/// MapLook has its sizes, MapSettings what the player chose.
class MapPass {
public:
    MapPass(const PipelineFactory& factory, id<MTLDevice> device);

    /// Call before the frame's render pass begins. The land is drawn anew only when
    /// MapSheet asks for it.
    void prepare(id<MTLCommandBuffer> commands, const MapMoment& moment,
                 const TerrainPass& built_in, PlayerHud& hud);

    /// Draws what the last prepare() left, over everything else.
    void encode(id<MTLRenderCommandEncoder> encoder) const;

    /// The map or its button in the player's room, as last drawn. Empty while hidden.
    [[nodiscard]] const std::optional<RoundTarget>& target() const { return target_; }

private:
    /// Puts the map where the player wants it, if at all.
    void hang(PlayerHud& hud);
    void fold(float seconds);
    /// Now, as it changes softly.
    [[nodiscard]] float radius() const;
    void lay_sheet(const MapLens& lens);

    id<MTLRenderPipelineState> disc_pipeline_;
    id<MTLRenderPipelineState> mark_pipeline_;
    id<MTLDepthStencilState> depth_;
    MapSheetPass land_;

    MapSheet sheet_;
    MapMarks marks_;
    /// Only to tell whether the land changed.
    const DrawnLand* seen_land_ = nullptr;
    std::optional<RoundTarget> target_;
    /// 0 is the map and 1 the button.
    float folded_;
    /// What it was last hung with.
    std::optional<HudPoint> point_;
    float hung_radius_ = 0.0F;

    VWMapDisc disc_{};
    std::span<const MapMark> placed_;
};

}  // namespace vw::client
