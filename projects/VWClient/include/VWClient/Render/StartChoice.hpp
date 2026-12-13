#pragma once

#include <VWClient/Render/FrameStart.hpp>

#import <Foundation/Foundation.h>

namespace vw::client {

/// Starts pictures early, or when the system proposes after a launch with "-StartEarly NO". Early ones
/// are ready 0.8 ms sooner, but on a headset the graphics chip takes 0.9 ms longer for them. Late
/// pictures let people who walk hang and catch up, while the land around them stays smooth.
class StartChoice {
public:
    [[nodiscard]] cp_time_t start_of(cp_frame_timing_t timing) const {
        return is_early_ ? FrameStart::early(timing) : FrameStart::usual(timing);
    }
    [[nodiscard]] const char* name() const { return is_early_ ? "" : "started as proposed"; }

private:
    bool is_early_ = [NSUserDefaults.standardUserDefaults objectForKey:@"StartEarly"] == nil ||
                     [NSUserDefaults.standardUserDefaults boolForKey:@"StartEarly"];
};

}  // namespace vw::client
