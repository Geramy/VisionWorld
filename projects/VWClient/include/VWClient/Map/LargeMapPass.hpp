#pragma once

#include <VWClient/Map/MapCitiesPass.hpp>
#include <VWClient/Map/MapDiscPass.hpp>
#include <VWClient/Map/MapMoment.hpp>
#include <VWClient/Map/MapSheetPass.hpp>
#include <VWClient/Map/OverviewPass.hpp>
#include <VWClientCore/Map/MapMarks.hpp>

#include <cstdint>
#include <optional>
#include <span>

namespace vw::client {

/// Draws the large map while it is open. Its picture of the land is drawn anew only
/// when the player moves the map, or land arrives.
class LargeMapPass {
public:
    LargeMapPass(const PipelineFactory& factory, id<MTLDevice> device);

    /// Call before the frame's render pass begins. `near_land` draws what is at hand
    /// around the player, until the overview of it has arrived.
    void prepare(id<MTLCommandBuffer> commands, const MapMoment& moment,
                 const TerrainPass& built_in, const MapSheetPass& near_land);

    /// Draws what the last prepare() left, over everything else.
    void encode(id<MTLRenderCommandEncoder> encoder) const;

private:
    /// The map is 40 degrees across, which takes about 1400 pixels of the display.
    static constexpr NSUInteger kPixels = 1024;

    void draw_land(id<MTLCommandBuffer> commands, const MapMoment& moment,
                   const TerrainPass& built_in, const MapSheetPass& near_land);
    void hang(const MapMoment& moment);
    /// True when the picture would show something else than it does.
    [[nodiscard]] bool has_changed(const MapMoment& moment);

    struct Drawn {
        wire::WorldPosition middle;
        float reach;
        const DrawnLand* near_land;
        std::uint32_t own_land;
    };

    id<MTLDevice> device_;
    MapDiscPass drawing_;
    OverviewPass overview_;
    MapCitiesPass city_drawing_;
    std::optional<CityMap> cities_;
    /// Only while the map is open.
    id<MTLTexture> picture_;
    std::optional<Drawn> drawn_;
    bool has_overview_ = false;

    VWMapDisc disc_{.opacity = 1.0F};
    MapMarks marks_;
    std::span<const MapMark> placed_;
};

}  // namespace vw::client
