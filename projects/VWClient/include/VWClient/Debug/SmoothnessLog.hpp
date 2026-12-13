#pragma once

#include <VWClientCore/Timing/FrameTally.hpp>
#include <VWClientCore/Timing/StageTally.hpp>

#import <Metal/Metal.h>

#include <cstddef>
#include <memory>
#include <mutex>

namespace vw::client {

/// Writes into startup.log how evenly the frames came: after 20 seconds, then every
/// minute, and when the world closes or pauses. Uneven ones make people feel sick.
class SmoothnessLog {
public:
    /// Call before `commands` start, with the time they must be ready, in seconds.
    void watch(id<MTLCommandBuffer> commands, double deadline) const;
    /// A frame the player sees at `shown_at`, in seconds, with so many other people around.
    /// `cpu_seconds` is the work of the drawing thread, or 0 when nobody measured it.
    void add(double shown_at, std::size_t people, double cpu_seconds = 0.0);
    /// How the processor's work for the next frame splits up. Not every device measures it.
    void add_stages(const StageTimes& times) { stages_.add(times); }
    /// Writes down the frames so far, without a wait, and starts anew.
    void next();
    /// What the log calls the frames from now on. It must live as long as the app.
    void name(const char* name) { name_ = name; }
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
    const char* name_ = "";
    StageTally stages_;
    bool has_started_ = false;
    bool is_first_ = true;
};

}  // namespace vw::client
