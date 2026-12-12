#include <VWClient/Debug/FrameMeter.hpp>

#include <VWClient/Debug/StartupLog.hpp>

#import <QuartzCore/QuartzCore.h>

#include <sys/utsname.h>

#include <string>

namespace vw::client {
namespace {

/// Everyone has arrived and the pipelines are warm after this long.
constexpr double kSettleSeconds = 8.0;
constexpr double kTurnSeconds = 10.0;
/// Frames that still hold what the turn before drew.
constexpr double kChangeSeconds = 0.5;
/// Each part gets two turns, so a headset that warms up slows down all parts alike.
constexpr std::size_t kRounds = 2;

const char* heat_of(NSProcessInfoThermalState state) {
    switch (state) {
        case NSProcessInfoThermalStateNominal:
            return "cool";
        case NSProcessInfoThermalStateFair:
            return "warm";
        case NSProcessInfoThermalStateSerious:
            return "hot";
        case NSProcessInfoThermalStateCritical:
            return "too hot";
    }
    return "unknown";
}

}  // namespace

FrameMeter::FrameMeter()
    : is_on_([NSUserDefaults.standardUserDefaults boolForKey:@"MeasureFrames"]) {}

void FrameMeter::start_work() {
    working_since_ = CACurrentMediaTime();
}

void FrameMeter::stop_work() {
    worked_ += CACurrentMediaTime() - working_since_;
}

void FrameMeter::watch(id<MTLCommandBuffer> commands, cp_frame_timing_t timing) {
    if (!is_on_ || CACurrentMediaTime() - turn_started_at_ < kChangeSeconds || turn_ == 0) {
        return;
    }
    const auto deadline = cp_time_to_cf_time_interval(cp_frame_timing_get_rendering_deadline(timing));
    const auto shared = shared_;
    const auto part = part_;
    [commands addCompletedHandler:^(id<MTLCommandBuffer> done) {
      const std::lock_guard lock{shared->mutex};
      shared->tallies[part].add_gpu(done.GPUEndTime - done.GPUStartTime,
                                    done.GPUEndTime > deadline);
    }];
}

void FrameMeter::end_frame(cp_frame_timing_t timing, std::size_t people) {
    const auto worked = worked_;
    worked_ = 0.0;
    if (!is_on_) {
        return;
    }
    const auto now = CACurrentMediaTime();
    if (turn_started_at_ == 0.0) {
        turn_started_at_ = now;
    }
    const auto seconds = now - turn_started_at_;
    if (turn_ > 0 && seconds >= kChangeSeconds) {
        const auto shown_at =
            cp_time_to_cf_time_interval(cp_frame_timing_get_presentation_time(timing));
        const std::lock_guard lock{shared_->mutex};
        shared_->tallies[part_].add_frame(shown_at, worked);
    }
    if (seconds < (turn_ == 0 ? kSettleSeconds : kTurnSeconds)) {
        return;
    }
    // Turn 0 only settles.
    const bool is_done = turn_ == kRounds * kParts.size();
    write_report(is_done, people);
    {
        const std::lock_guard lock{shared_->mutex};
        shared_->tallies[part_].pause();
    }
    is_on_ = !is_done;
    part_ = turn_ % kParts.size();
    ++turn_;
    turn_started_at_ = now;
}

void FrameMeter::write_report(bool is_done, std::size_t people) const {
    utsname machine{};
    uname(&machine);
    NSProcessInfo* process = NSProcessInfo.processInfo;
    std::string text = std::string{machine.machine} + ", " +
                       process.operatingSystemVersionString.UTF8String + ", " +
                       heat_of(process.thermalState) + ", " + std::to_string(people) +
                       " other people\n";
    {
        const std::lock_guard lock{shared_->mutex};
        for (std::size_t i = 0; i < kParts.size(); ++i) {
            std::string name{kParts[i].name};
            name.resize(12, ' ');
            text += name + shared_->tallies[i].summary() + "\n";
        }
    }
    text += is_done ? "Done\n" : "Still measuring\n";

    NSURL* folder = [NSFileManager.defaultManager URLsForDirectory:NSDocumentDirectory
                                                         inDomains:NSUserDomainMask]
                        .firstObject;
    [@(text.c_str()) writeToURL:[folder URLByAppendingPathComponent:@"frame-times.txt"]
                     atomically:YES
                       encoding:NSUTF8StringEncoding
                          error:nil];
    if (is_done) {
        StartupLog::write("Frame times are ready");
    }
}

}  // namespace vw::client
