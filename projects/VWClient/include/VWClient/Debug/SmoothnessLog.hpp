#pragma once

#include <VWClientCore/Timing/FrameTally.hpp>

#import <CompositorServices/CompositorServices.h>
#import <Metal/Metal.h>

#include <cstddef>
#include <memory>
#include <mutex>

namespace vw::client {

/// Writes into startup.log how evenly the frames came: after 20 seconds, then every
/// minute, and when the world closes or pauses. Uneven ones make people feel sick.
class SmoothnessLog {
public:
    /// Call before `commands` start, with the time they must be ready.
    void watch(id<MTLCommandBuffer> commands, cp_frame_timing_t timing) const;
    /// A frame the player sees at `shown_at`, in seconds, with so many other people around.
    void add(double shown_at, std::size_t people);
    /// No more frames for now.
    void finish();

private:
    /// The graphics chip reports on a thread of its own, also after the world closed.
    struct Shared {
        std::mutex mutex;
        FrameTally frames;
    };

    /// All frames so far, and starts anew.
    [[nodiscard]] FrameTally take();

    std::shared_ptr<Shared> shared_ = std::make_shared<Shared>();
    double started_at_ = 0.0;
    double shown_at_ = 0.0;
    std::size_t most_people_ = 0;
    bool has_started_ = false;
    bool is_first_ = true;
};

}  // namespace vw::client
