#pragma once

#import <CompositorServices/CompositorServices.h>

namespace vw::client {

/// When to read where the head is and start to draw.
class FrameStart {
public:
    /// The system's moment leaves next to no time to spare, so it is a little earlier. The
    /// head moves on meanwhile, but the headset sets the picture right before it shows it.
    [[nodiscard]] static cp_time_t early(cp_frame_timing_t timing);
    /// What the system takes for best.
    [[nodiscard]] static cp_time_t usual(cp_frame_timing_t timing) {
        return cp_frame_timing_get_optimal_input_time(timing);
    }
};

}  // namespace vw::client
