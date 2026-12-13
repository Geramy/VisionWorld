#pragma once

#include <VWClient/Debug/MeasuredPart.hpp>
#include <VWClient/Debug/MeterNews.hpp>
#include <VWClient/Render/WorldMoment.hpp>
#include <VWClientCore/Timing/FrameTally.hpp>

#import <CompositorServices/CompositorServices.h>
#import <Metal/Metal.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <memory>
#include <mutex>
#include <string>

namespace vw::client {

/// Finds out what each part of a frame costs on a real headset. It draws pictures with very
/// different work, one kind after the other and all of them once more in the opposite order, and
/// writes what each took into startup.log at once and into frame-times.txt at the end. Launch with
/// "-MeasureFrames YES"; it starts 20 seconds after the world opened, takes two and a half
/// minutes, and tells the player before and after.
class FrameMeter {
public:
    /// `news` must outlive the meter.
    explicit FrameMeter(MeterNews& news);

    /// The player sees a picture that is there for measuring only.
    [[nodiscard]] bool is_measuring() const { return is_on_ && turn_ > 0; }
    /// Makes the picture one of the kind that has its turn.
    void apply_to(WorldMoment& moment) const;

    /// The processor starts to work on a frame, or goes on after a wait.
    void start_work();
    void stop_work();
    /// So far for this frame, in seconds.
    [[nodiscard]] double worked() const { return worked_; }
    /// Call before `commands` start.
    void watch(id<MTLCommandBuffer> commands, cp_drawable_t drawable);
    void end_frame(cp_frame_timing_t timing, std::size_t people);

private:
    static constexpr std::size_t kTurns = 2 * kMeasuredParts.size();

    /// How a turn went.
    struct Result {
        FrameTally tally;
        /// For all eyes together.
        std::size_t pixels = 0;
        NSProcessInfoThermalState heat = NSProcessInfoThermalStateNominal;
    };
    /// The graphics chip reports on a thread of its own, also after the world closed.
    struct Shared {
        std::mutex mutex;
        std::array<Result, kTurns> results;
    };

    /// Turn 0 waits until everyone has arrived. The second round goes backwards, so what changes
    /// slowly, such as the heat, weighs the same on all parts.
    [[nodiscard]] static const MeasuredPart& part_of(std::size_t turn) {
        return kMeasuredParts[std::min(turn - 1, kTurns - turn)];
    }
    [[nodiscard]] const MeasuredPart& part() const { return part_of(turn_); }
    [[nodiscard]] bool is_settled(double now) const;
    /// Tells the player in time what comes, and that it is over.
    void keep_informed(double now);
    void start_turn(std::size_t turn, double now);
    [[nodiscard]] std::string report(std::size_t turn) const;

    MeterNews& news_;
    bool is_on_;
    std::shared_ptr<Shared> shared_ = std::make_shared<Shared>();
    std::size_t turn_ = 0;
    double turn_started_at_ = 0.0;
    double ended_at_ = 0.0;
    double working_since_ = 0.0;
    double worked_ = 0.0;
};

}  // namespace vw::client
