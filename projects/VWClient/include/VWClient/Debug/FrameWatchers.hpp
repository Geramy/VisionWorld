#pragma once

#include <VWClient/Debug/FrameMeter.hpp>
#include <VWClient/Debug/SmoothnessLog.hpp>

namespace vw::client {

/// Everyone who wants to know how long the frames take.
struct FrameWatchers {
    FrameMeter meter;
    SmoothnessLog smoothness;

    /// Call before `commands` start, with the time they must be ready.
    void watch(id<MTLCommandBuffer> commands, cp_frame_timing_t timing) {
        meter.watch(commands, timing);
        smoothness.watch(commands, cp_time_to_cf_time_interval(
                                       cp_frame_timing_get_rendering_deadline(timing)));
    }

    /// With so many other people around.
    void end_frame(cp_frame_timing_t timing, std::size_t people) {
        smoothness.add(cp_time_to_cf_time_interval(cp_frame_timing_get_presentation_time(timing)), people,
                       meter.worked());
        meter.end_frame(timing, people);
    }
};

}  // namespace vw::client
