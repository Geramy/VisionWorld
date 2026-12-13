#pragma once

#include <VWClientCore/Timing/FrameTally.hpp>

#import <CompositorServices/CompositorServices.h>
#import <Metal/Metal.h>

#include <array>
#include <cstddef>
#include <memory>
#include <mutex>

namespace vw::client {

/// Measures frames with and without the costly parts of the world, and writes
/// frame-times.txt in the app's Documents folder. Launch with "-MeasureFrames YES";
/// it takes about a minute and a half.
class FrameMeter {
public:
    FrameMeter();

    [[nodiscard]] bool is_on() const { return is_on_; }
    /// What to draw in this frame.
    [[nodiscard]] bool shows_clouds() const { return !is_on_ || kParts[part_].clouds; }
    [[nodiscard]] bool shows_people() const { return !is_on_ || kParts[part_].people; }

    /// The processor starts to work on a frame, or goes on after a wait.
    void start_work();
    void stop_work();
    /// So far for this frame, in seconds.
    [[nodiscard]] double worked() const { return worked_; }
    /// Call before `commands` start, with the time they must be ready.
    void watch(id<MTLCommandBuffer> commands, cp_frame_timing_t timing);
    void end_frame(cp_frame_timing_t timing, std::size_t people);

private:
    struct Part {
        const char* name;
        bool clouds;
        bool people;
    };
    static constexpr std::array kParts{
        Part{"everything", true, true},
        Part{"no clouds", false, true},
        Part{"no people", true, false},
        Part{"neither", false, false},
    };
    using Tallies = std::array<FrameTally, kParts.size()>;

    /// The graphics chip reports on a thread of its own, also after the world closed.
    struct Shared {
        std::mutex mutex;
        Tallies tallies;
    };

    void write_report(bool is_done, std::size_t people) const;

    bool is_on_;
    std::shared_ptr<Shared> shared_ = std::make_shared<Shared>();
    std::size_t part_ = 0;
    std::size_t turn_ = 0;
    double turn_started_at_ = 0.0;
    double working_since_ = 0.0;
    double worked_ = 0.0;
};

}  // namespace vw::client
