#pragma once

#include <VWClientCore/Timing/FrameTally.hpp>
#include <VWClientCore/Timing/StageTally.hpp>

#import <Metal/Metal.h>

#include <cstddef>
#include <functional>
#include <memory>
#include <mutex>

namespace vw::client {

/// Writes into startup.log how evenly the frames came: after 20 seconds, then every
/// minute, and when the world closes or pauses. Uneven ones make people feel sick.
class SmoothnessLog {
public:
    /// What is planned for a picture. All times are in seconds.
    struct Plan {
        /// It must be ready by then.
        double deadline;
        double shown_at;
        /// The world is hidden, so there is next to nothing to draw.
        bool is_dark = false;
        /// For all eyes together.
        std::size_t pixels = 0;
        /// How finely the system wants it drawn, up to 1. 0 where it does not say.
        float quality = 0.0F;
    };

    /// So many frames had them and so many did not; see DetailKeeper.
    struct Details {
        std::size_t with = 0;
        std::size_t without = 0;
    };
    struct Tallies {
        FrameTally frames;
        /// These are among the frames as well.
        FrameTally dark;
        Details details;
        ChipStageTally chip;
        /// Of the last picture.
        std::size_t pixels = 0;
        float quality = 0.0F;
    };

    /// Call before `commands` start.
    void watch(id<MTLCommandBuffer> commands, const Plan& plan) const;
    /// What the graphics chip did for a picture. `this` may be gone when the result is called.
    [[nodiscard]] std::function<void(const ChipTimes&)> chip_times() const;
    /// A frame the player sees at `shown_at`, in seconds, with so many other people around.
    /// `cpu_seconds` is the work of the drawing thread, or 0 when nobody measured it.
    void add(double shown_at, std::size_t people, double cpu_seconds = 0.0);
    /// How the processor's work for the next frame splits up. Not every device measures it.
    /// One that took far too long gets a line of its own at once.
    void add_stages(const StageTimes& times);
    /// Whether the next frame may have fine details. The log tells how many had.
    void note_details(bool are_there);
    /// What the log calls the frames from now on. It must live as long as the app.
    void name(const char* name) { name_ = name; }
    /// No more frames for now.
    void finish();

private:
    /// The graphics chip reports on a thread of its own, also after the world closed.
    struct Shared {
        std::mutex mutex;
        Tallies tallies;
    };

    /// Writes down the frames so far, without a wait, and starts anew.
    void next();
    /// All frames so far, and starts anew.
    [[nodiscard]] Tallies take();

    std::shared_ptr<Shared> shared_ = std::make_shared<Shared>();
    double started_at_ = 0.0;
    double shown_at_ = 0.0;
    std::size_t most_people_ = 0;
    const char* name_ = "";
    FrameStageTally stages_;
    bool has_started_ = false;
    bool is_first_ = true;
};

}  // namespace vw::client
