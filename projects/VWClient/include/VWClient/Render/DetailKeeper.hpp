#pragma once

#include <VWClientCore/Timing/SpareTime.hpp>

#import <Metal/Metal.h>

#include <memory>
#include <mutex>

namespace vw::client {

/// Asks the graphics chip when it was ready, and leaves out fine details while that is too late.
/// Where the player chose themselves it only tells them; see LatePictures.
/// Launch with "-FineDetails always" or "never" to compare.
class DetailKeeper {
public:
    DetailKeeper();

    /// Call before `commands` start. They draw the world, and not the dark around a journey, and must
    /// be ready at `deadline`, in seconds.
    void watch(id<MTLCommandBuffer> commands, double deadline) const;
    /// For the picture that is seen at `shown_at`, in seconds.
    void follow(double shown_at);

    [[nodiscard]] bool has_time() const { return has_time_; }

private:
    enum class Choice { ByTime, Always, Never };

    /// The graphics chip reports on a thread of its own, also after the world closed.
    struct Shared {
        std::mutex mutex;
        SpareTime time;
    };

    Choice choice_;
    bool has_time_;
    std::shared_ptr<Shared> shared_ = std::make_shared<Shared>();
};

}  // namespace vw::client
