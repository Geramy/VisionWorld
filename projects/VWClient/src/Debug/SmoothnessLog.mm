#include <VWClient/Debug/SmoothnessLog.hpp>

#include <VWClient/Debug/StartupLog.hpp>

#import <Foundation/Foundation.h>

#include <algorithm>
#include <format>
#include <utility>

namespace vw::client {
namespace {

void write(const FrameTally& frames, double seconds, std::size_t people) {
    constexpr double kMilliseconds = 1000.0;
    const auto heat = NSProcessInfo.processInfo.thermalState;
    StartupLog::write(std::format(
        "Last {:.0f} seconds: {:.1f} Hz, {} frames, {} missed, longest wait {:.0f} ms, {} drawn too late, "
        "processor half {:.1f} ms, 95% {:.1f} ms, worst {:.1f} ms, "
        "graphics chip half {:.1f} ms, 95% {:.1f} ms, worst {:.1f} ms, time to spare half {:.1f} ms, 5% {:.1f} ms, "
        "up to {} others{}",
        seconds, frames.refresh_hz(), frames.frame_count(), frames.missed_count(),
        frames.longest_gap() * kMilliseconds, frames.late_count(), frames.cpu_seconds(0.5) * kMilliseconds,
        frames.cpu_seconds(0.95) * kMilliseconds, frames.cpu_seconds(1.0) * kMilliseconds,
        frames.gpu_seconds(0.5) * kMilliseconds,
        frames.gpu_seconds(0.95) * kMilliseconds, frames.gpu_seconds(1.0) * kMilliseconds,
        frames.spare_seconds(0.5) * kMilliseconds, frames.spare_seconds(0.05) * kMilliseconds, people,
        heat >= NSProcessInfoThermalStateSerious ? ", hot" : ""));
}

}  // namespace

void SmoothnessLog::watch(id<MTLCommandBuffer> commands, double deadline) const {
    const auto shared = shared_;
    [commands addCompletedHandler:^(id<MTLCommandBuffer> done) {
      const std::lock_guard lock{shared->mutex};
      shared->frames.add_gpu(done.GPUEndTime - done.GPUStartTime, deadline - done.GPUEndTime);
    }];
}

void SmoothnessLog::add(double shown_at, std::size_t people, double cpu_seconds) {
    if (!std::exchange(has_started_, true)) {
        started_at_ = shown_at;
    }
    shown_at_ = shown_at;
    most_people_ = std::max(most_people_, people);
    {
        const std::lock_guard lock{shared_->mutex};
        shared_->frames.add_frame(shown_at, cpu_seconds);
    }
    const auto seconds = shown_at - started_at_;
    if (seconds < (is_first_ ? 20.0 : 60.0)) {
        return;
    }
    is_first_ = false;
    // Adding up and writing take longer than a frame may wait.
    const auto frames = take();
    const auto most_people = std::exchange(most_people_, 0);
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{
      write(frames, seconds, most_people);
    });
}

void SmoothnessLog::finish() {
    const auto frames = take();
    if (frames.frame_count() > 1) {
        write(frames, shown_at_ - started_at_, std::exchange(most_people_, 0));
    }
}

FrameTally SmoothnessLog::take() {
    has_started_ = false;
    const std::lock_guard lock{shared_->mutex};
    return std::exchange(shared_->frames, {});
}

}  // namespace vw::client
