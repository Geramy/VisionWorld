#pragma once

#include <VWClient/Debug/MeterNews.hpp>
#include <VWClient/Render/WorldMoment.hpp>
#include <VWClientCore/Timing/FrameTally.hpp>

#import <CompositorServices/CompositorServices.h>
#import <Metal/Metal.h>

#include <array>
#include <cstddef>
#include <memory>
#include <mutex>
#include <string>

namespace vw::client {

/// A kind of picture whose times are measured.
struct MeasuredPart {
    const char* name;
    FrameParts parts = FrameParts::all();
    /// Hides the world as a journey does.
    bool is_dark = false;
};

/// Finds out whether the time of the graphics chip says anything about what we draw. It
/// draws pictures with very different work, one after the other, and writes what each took
/// into frame-times.txt and startup.log. Launch with "-MeasureFrames YES"; it starts 20
/// seconds after the world opened, takes half a minute, and tells the player before and after.
class FrameMeter {
public:
    /// `news` must outlive the meter.
    explicit FrameMeter(MeterNews& news);

    /// The player sees a picture that is there for measuring only.
    [[nodiscard]] bool is_measuring() const { return is_on_ && turn_ > 0; }
    void leave_out_parts(WorldMoment& moment) const;

    /// The processor starts to work on a frame, or goes on after a wait.
    void start_work();
    void stop_work();
    /// So far for this frame, in seconds.
    [[nodiscard]] double worked() const { return worked_; }
    /// Call before `commands` start.
    void watch(id<MTLCommandBuffer> commands, cp_drawable_t drawable);
    void end_frame(cp_frame_timing_t timing, std::size_t people);

private:
    static constexpr std::array kParts{
        MeasuredPart{.name = "normal"},
        MeasuredPart{.name = "no people", .parts = FrameParts::all().without(FramePart::People).without(FramePart::Names)},
        MeasuredPart{.name = "only sky",
                     .parts = FrameParts::only(FramePart::Sky).with(FramePart::Clouds)},
        MeasuredPart{.name = "nothing", .parts = FrameParts::none(), .is_dark = true},
        MeasuredPart{.name = "normal again"},
    };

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
        std::array<Result, kParts.size()> results;
    };

    /// Turn 0 waits until everyone has arrived.
    [[nodiscard]] const MeasuredPart& part() const { return kParts[turn_ - 1]; }
    [[nodiscard]] bool is_settled(double now) const;
    /// Tells the player in time what comes, and that it is over.
    void keep_informed(double now);
    void start_turn(std::size_t turn, double now);
    [[nodiscard]] std::string report(std::size_t people) const;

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
