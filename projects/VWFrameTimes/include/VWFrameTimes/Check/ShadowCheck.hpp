#pragma once

#import <Metal/Metal.h>

namespace vw::frame_times {

/// Fails when the shadows that are kept for a town are not where they would be if they were
/// worked out now: after the scene began somewhere else, after something was hidden, and after the sun went on. Also
/// when a sun that creeps has any of them worked out anew.
class ShadowCheck {
public:
    explicit ShadowCheck(id<MTLDevice> device) : device_(device) {}

    [[nodiscard]] bool run() const;

private:
    id<MTLDevice> device_;
};

}  // namespace vw::frame_times
