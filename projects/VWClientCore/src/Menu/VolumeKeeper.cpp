#include <VWClientCore/Menu/VolumeKeeper.hpp>

#include <algorithm>

namespace vw::client {

WindowStep VolumeKeeper::next(const Scene& scene, double now) {
    if (scene.is_wanted != scene.has_volume) {
        useful_at_ = now;
        // The system may ignore a request, so it is made again.
        if (now < ask_at_) {
            return WindowStep::None;
        }
        ask_at_ = now + WindowKeeper::kRetrySeconds;
        return scene.is_wanted ? WindowStep::Open : WindowStep::Close;
    }
    ask_at_ = 0.0;
    if (!scene.is_wanted) {
        wait_ = kFirstWaitSeconds;
        replace_at_ = 0.0;
        return WindowStep::None;
    }
    if (scene.is_useful) {
        useful_at_ = now;
        // It has proved itself.
        if (now >= replace_at_) {
            wait_ = kFirstWaitSeconds;
        }
        return WindowStep::None;
    }
    if (now - useful_at_ < kPatienceSeconds || now < replace_at_) {
        return WindowStep::None;
    }
    replace_at_ = now + wait_;
    wait_ *= 2.0;
    return WindowStep::Close;
}

}  // namespace vw::client
