#pragma once

#include <VWClient/Sign/SignPicture.hpp>

#include <dispatch/dispatch.h>

#include <ctime>
#include <memory>

namespace vw::client {

/// The time of day as a sign in the player's view, as the world covers every other
/// clock. Launch with "-ShowClock YES" to see it.
class HudClock {
public:
    HudClock();

    /// Call once a frame. It paints once a minute, on another thread.
    void update();

    [[nodiscard]] SignNews& news() { return *news_; }

private:
    /// The painting may still run when this is gone.
    std::shared_ptr<SignNews> news_ = std::make_shared<SignNews>();
    dispatch_queue_t painting_;
    /// 0 while there is no clock.
    std::time_t minute_ = 0;
};

}  // namespace vw::client
