#pragma once

#include <VWClient/Debug/FrameMeter.hpp>
#include <VWClient/Debug/SmoothnessLog.hpp>
#include <VWClient/Debug/StartTrial.hpp>

#include <cstddef>
#include <utility>

namespace vw::client {

/// Everyone who wants to know how long the frames take.
struct FrameWatchers {
    FrameMeter meter;
    SmoothnessLog smoothness;
    StartTrial start;
    bool had_grown_row = false;

    /// Call before `commands` start, with the time they must be ready.
    void watch(id<MTLCommandBuffer> commands, cp_frame_timing_t timing) {
        meter.watch(commands, timing);
        smoothness.watch(commands, cp_time_to_cf_time_interval(
                                       cp_frame_timing_get_rendering_deadline(timing)));
    }

    /// With so many other people around.
    void end_frame(cp_frame_timing_t timing, std::size_t people, bool has_grown_row) {
        const auto shown_at = cp_time_to_cf_time_interval(cp_frame_timing_get_presentation_time(timing));
        if (std::exchange(had_grown_row, has_grown_row) != has_grown_row) {
            smoothness.next();
        }
        smoothness.name(start.name(has_grown_row));
        smoothness.add(shown_at, people, meter.worked());
        if (start.follow(shown_at)) {
            smoothness.next();
        }
        meter.end_frame(timing, people);
    }
};

}  // namespace vw::client
