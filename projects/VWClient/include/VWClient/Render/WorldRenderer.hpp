#pragma once

#include <VWClient/Debug/FrameCapture.hpp>
#include <VWClient/Debug/FrameWatchers.hpp>
#include <VWClient/Hud/HudFit.hpp>
#include <VWClient/Input/HeadTracker.hpp>
#include <VWClient/Look/OwnBody.hpp>
#include <VWClient/Render/GazeAreas.hpp>
#include <VWClient/Render/GroundMask.hpp>
#include <VWClient/Render/WorldPasses.hpp>

namespace vw::client {

/// Draws what the headset shows next, and tells it what can be pinched.
class WorldRenderer {
public:
    /// `sign` and `options` must outlive this.
    WorldRenderer(cp_layer_renderer_t layer, id<MTLDevice> device, SignNews& sign,
                  OptionsLink& options);

    void draw(cp_drawable_t drawable, HeadTracker& head, OwnBody& body, WorldMoment moment,
              FrameWatchers& watchers);

    /// What was drawn last.
    [[nodiscard]] const WorldPasses& world() const { return world_; }

private:
    void draw_gaze_areas(id<MTLCommandBuffer> commands, cp_drawable_t drawable,
                         EyePicture picture, PassTimes& times, const simd_float4x4& room_from_head,
                         const std::optional<OptionsMoment>& options);
    /// Not with "-GazeOnButtons NO".
    void add_row_of_buttons();

    id<MTLCommandQueue> queue_;
    PipelineFactory pipelines_;
    WorldPasses world_;
    HudFit hud_fit_;
    GroundMask ground_;
    GazeAreas gaze_areas_;
    FrameCapture capture_;
};

}  // namespace vw::client
