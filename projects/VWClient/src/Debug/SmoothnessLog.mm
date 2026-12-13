#include <VWClient/Debug/SmoothnessLog.hpp>

#include <VWClient/Debug/MemoryUse.hpp>
#include <VWClient/Debug/StackUse.hpp>
#include <VWClient/Debug/StartupLog.hpp>

#import <Foundation/Foundation.h>

#include <algorithm>
#include <format>
#include <numeric>
#include <string>
#include <utility>

namespace vw::client {
namespace {

constexpr double kMilliseconds = 1000.0;

std::string in_words(const FrameTally& dark) {
    const auto count = dark.gpu_count();
    return count == 0 ? "" : std::format(", {} dark ones with graphics chip half {:.1f} ms, worst {:.1f} ms", count,
                                         dark.gpu_seconds(0.5) * kMilliseconds, dark.gpu_seconds(1.0) * kMilliseconds);
}

std::string in_words(const SmoothnessLog::Details& details) {
    const auto all = details.with + details.without;
    return all == 0 ? "" : std::format(", fine details in {:.0f} % of the frames",
                                       100.0 * static_cast<double>(details.with) / static_cast<double>(all));
}

void write(const SmoothnessLog::Tallies& tallies, double seconds, std::size_t people, const char* name,
           const FrameStageTally& stages) {
    const auto& frames = tallies.frames;
    const auto heat = NSProcessInfo.processInfo.thermalState;
    StartupLog::write(std::format(
        "Last {:.0f} seconds{}{}: {:.1f} Hz, {} frames, {} missed, longest wait {:.0f} ms, "
        "{} drawn too late, {} of them even after their moment, "
        "processor half {:.2f} ms, 95% {:.2f} ms, worst {:.1f} ms, "
        "graphics chip half {:.1f} ms, 95% {:.1f} ms, worst {:.1f} ms, time to spare half {:.1f} ms, 5% {:.1f} ms, "
        "{:.2f} million pixels{}, up to {} others{}{}",
        seconds, *name == '\0' ? "" : ", ", name, frames.refresh_hz(), frames.frame_count(), frames.missed_count(),
        frames.longest_gap() * kMilliseconds, frames.late_count(), frames.unseen_count(),
        frames.cpu_seconds(0.5) * kMilliseconds, frames.cpu_seconds(0.95) * kMilliseconds,
        frames.cpu_seconds(1.0) * kMilliseconds, frames.gpu_seconds(0.5) * kMilliseconds,
        frames.gpu_seconds(0.95) * kMilliseconds, frames.gpu_seconds(1.0) * kMilliseconds,
        frames.spare_seconds(0.5) * kMilliseconds, frames.spare_seconds(0.05) * kMilliseconds,
        static_cast<double>(tallies.pixels) / 1e6,
        tallies.quality > 0.0F ? std::format(" at quality {:.2f}", tallies.quality) : "", people,
        in_words(tallies.dark) + in_words(tallies.details),
        heat >= NSProcessInfoThermalStateSerious ? ", hot" : ""));
    if (!tallies.chip.empty()) {
        StartupLog::write("Of the graphics chip's time, half and 95%: " + tallies.chip.summary());
    }
    if (!stages.empty()) {
        StartupLog::write("Of the processor's time, half and 95%: " + stages.summary());
    }
}

}  // namespace

void SmoothnessLog::watch(id<MTLCommandBuffer> commands, const Plan& plan) const {
    const auto shared = shared_;
    const auto planned = plan;
    [commands addCompletedHandler:^(id<MTLCommandBuffer> done) {
      const std::lock_guard lock{shared->mutex};
      const auto seconds = done.GPUEndTime - done.GPUStartTime;
      const auto spare = planned.deadline - done.GPUEndTime;
      shared->tallies.pixels = planned.pixels;
      shared->tallies.quality = planned.quality;
      auto& frames = shared->tallies.frames;
      frames.add_gpu(seconds, spare);
      if (done.GPUEndTime > planned.shown_at) {
          frames.add_unseen();
      }
      if (planned.is_dark) {
          shared->tallies.dark.add_gpu(seconds, spare);
      }
    }];
}

std::function<void(const ChipTimes&)> SmoothnessLog::chip_times() const {
    return [shared = shared_](const ChipTimes& times) {
        const std::lock_guard lock{shared->mutex};
        shared->tallies.chip.add(times);
    };
}

void SmoothnessLog::add(double shown_at, std::size_t people, double cpu_seconds) {
    if (!std::exchange(has_started_, true)) {
        started_at_ = shown_at;
    }
    shown_at_ = shown_at;
    most_people_ = std::max(most_people_, people);
    {
        const std::lock_guard lock{shared_->mutex};
        shared_->tallies.frames.add_frame(shown_at, cpu_seconds);
    }
    if (shown_at - started_at_ >= (is_first_ ? 20.0 : 60.0)) {
        next();
    }
}

void SmoothnessLog::note_details(bool are_there) {
    const std::lock_guard lock{shared_->mutex};
    auto& details = shared_->tallies.details;
    ++(are_there ? details.with : details.without);
}

void SmoothnessLog::add_stages(const StageTimes& times) {
    constexpr double kFarTooLong = 0.008;
    stages_.add(times);
    if (std::accumulate(times.begin(), times.end(), 0.0) < kFarTooLong) {
        return;
    }
    auto line = "A picture took long: " + FrameStageTally::in_words(times);
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{
      StartupLog::write(line);
    });
}

void SmoothnessLog::next() {
    is_first_ = false;
    const auto seconds = shown_at_ - started_at_;
    const auto tallies = take();
    const auto most_people = std::exchange(most_people_, 0);
    const auto* name = name_;
    const auto stages = std::exchange(stages_, {});
    if (tallies.frames.frame_count() < 2) {
        return;
    }
    const auto stack = StackUse::in_words();
    // Adding up and writing take longer than a frame may wait.
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{
      StartupLog::write(stack);
      StartupLog::write(MemoryUse::now().in_words());
      write(tallies, seconds, most_people, name, stages);
    });
}

void SmoothnessLog::finish() {
    const auto tallies = take();
    if (tallies.frames.frame_count() > 1) {
        write(tallies, shown_at_ - started_at_, std::exchange(most_people_, 0), name_, std::exchange(stages_, {}));
    }
}

SmoothnessLog::Tallies SmoothnessLog::take() {
    has_started_ = false;
    const std::lock_guard lock{shared_->mutex};
    return std::exchange(shared_->tallies, {});
}

}  // namespace vw::client
