#pragma once

#include <VWClient/Debug/FrameMeter.hpp>
#include <VWClient/Debug/SmoothnessLog.hpp>
#include <VWClient/Debug/StageWatch.hpp>
#include <VWClient/Debug/StartTrial.hpp>

namespace vw::client {

/// Everyone who wants to know how long the frames take.
struct FrameWatchers {
    FrameMeter meter;
    SmoothnessLog smoothness;
    StartTrial start;
    StageWatch stages;

    /// Call before `commands` start. `is_dark` when they hide the world.
    void watch(id<MTLCommandBuffer> commands, cp_frame_timing_t timing, bool is_dark) {
        meter.watch(commands, timing);
        smoothness.watch(
            commands,
            {.deadline = cp_time_to_cf_time_interval(cp_frame_timing_get_rendering_deadline(timing)),
             .shown_at = cp_time_to_cf_time_interval(cp_frame_timing_get_presentation_time(timing)),
             .is_dark = is_dark});
    }

    /// With so many other people around.
    void end_frame(cp_frame_timing_t timing, std::size_t people) {
        const auto shown_at = cp_time_to_cf_time_interval(cp_frame_timing_get_presentation_time(timing));
        smoothness.name(start.name());
        smoothness.add_stages(stages.take());
        smoothness.add(shown_at, people, meter.worked());
        if (start.follow(shown_at)) {
            smoothness.next();
        }
        meter.end_frame(timing, people);
    }
};

}  // namespace vw::client
