#pragma once

#include <VWClient/Debug/FrameMeter.hpp>
#include <VWClient/Debug/PassTimes.hpp>
#include <VWClient/Debug/SmoothnessLog.hpp>
#include <VWClient/Debug/StageWatch.hpp>
#include <VWClient/Render/DetailKeeper.hpp>
#include <VWClient/Render/LayerReader.hpp>
#include <VWClient/Render/StartChoice.hpp>

namespace vw::client {

/// Everyone who wants to know how long the frames take.
struct FrameWatchers {
    FrameMeter meter;
    SmoothnessLog smoothness;
    StartChoice start;
    StageWatch stages;
    DetailKeeper details;
    PassTimes passes;
    cp_layer_renderer_t layer;

    FrameWatchers(MeterNews& news, cp_layer_renderer_t drawn_on)
        : meter(news), passes(cp_layer_renderer_get_device(drawn_on)), layer(drawn_on) {}

    /// Call before `commands` start. `is_dark` when they hide the world.
    void watch(id<MTLCommandBuffer> commands, cp_drawable_t drawable, bool is_dark) {
        if (meter.is_measuring()) {
            meter.watch(commands, drawable);
            return;
        }
        const auto timing = cp_drawable_get_frame_timing(drawable);
        const auto deadline = cp_time_to_cf_time_interval(cp_frame_timing_get_rendering_deadline(timing));
        if (!is_dark) {
            details.watch(commands, deadline);
        }
        smoothness.watch(
            commands,
            {.deadline = deadline,
             .shown_at = cp_time_to_cf_time_interval(cp_frame_timing_get_presentation_time(timing)),
             .is_dark = is_dark,
             .pixels = LayerReader::pixels_of(drawable),
             .quality = cp_layer_renderer_get_render_quality(layer)});
        if (!is_dark) {
            passes.watch(commands, smoothness.chip_times());
        }
    }

    /// With so many other people around.
    void end_frame(cp_frame_timing_t timing, std::size_t people) {
        if (meter.is_measuring()) {
            // Other pictures than the player usually sees would spoil the log. All start the same way.
            smoothness.finish();
            (void)stages.take();
            meter.end_frame(timing, people);
            return;
        }
        const auto shown_at = cp_time_to_cf_time_interval(cp_frame_timing_get_presentation_time(timing));
        smoothness.name(start.name());
        smoothness.add_stages(stages.take());
        details.follow(shown_at);
        smoothness.note_details(details.has_time());
        smoothness.add(shown_at, people, meter.worked());
        meter.end_frame(timing, people);
    }
};

}  // namespace vw::client
