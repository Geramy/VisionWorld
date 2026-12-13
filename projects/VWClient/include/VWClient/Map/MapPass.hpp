#pragma once

#include <VWClient/Hud/PlayerHud.hpp>
#include <VWClient/Map/MapDiscPass.hpp>
#include <VWClient/Map/MapMoment.hpp>
#include <VWClient/Map/MapSheetPass.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClientCore/Map/MapLook.hpp>
#include <VWClientCore/Map/MapMarks.hpp>
#include <VWClientCore/Map/MapSheet.hpp>
#include <VWClientCore/World/SceneFollower.hpp>

#include <cstdint>
#include <optional>
#include <span>

namespace vw::client {

/// Draws the small round map in the player's view, or the button that it folds to.
/// MapLook has its sizes, MapSettings what the player chose.
class MapPass {
public:
    explicit MapPass(const PipelineFactory& factory);

    /// Call before the frame's render pass begins. The land is drawn anew only when
    /// MapSheet asks for it.
    void prepare(id<MTLCommandBuffer> commands, const MapMoment& moment,
                 const TerrainPass& built_in, PlayerHud& hud);

    /// Where to look to pinch it, in the player's room. Empty while it is not shown.
    [[nodiscard]] std::optional<RoundTarget> target(const PlayerHud& hud) const;

    [[nodiscard]] const MapSheetPass& land() const { return land_; }

    /// Draws what the last prepare() left, over everything else.
    void encode(id<MTLRenderCommandEncoder> encoder) const;

private:
    /// Puts the map where the player wants it, if at all. The large one replaces it.
    void hang(PlayerHud& hud, bool is_replaced);
    void fold(float seconds);
    /// Now, as it changes softly.
    [[nodiscard]] float radius() const;
    void lay_sheet(const MapLens& lens);

    MapDiscPass drawing_;
    MapSheetPass land_;

    MapSheet sheet_;
    SceneFollower scene_;
    MapMarks marks_{{.size = MapLook::kMarkSize}};
    bool is_shown_ = false;
    /// False while only the button is there: it needs no picture of the land.
    bool has_land_ = false;
    /// What it was last hung with.
    std::optional<HudPoint> point_;
    float hung_radius_ = 0.0F;
    /// 0 is the map and 1 the button.
    float folded_;
    /// Only to tell whether the land changed.
    const DrawnLand* seen_land_ = nullptr;
    std::uint32_t seen_own_land_ = 0;

    VWMapDisc disc_{};
    std::span<const MapMark> placed_;
};

}  // namespace vw::client
