#include <VWClient/Debug/SmoothnessLog.hpp>

#include <VWClient/Debug/StartupLog.hpp>

#import <Foundation/Foundation.h>

#include <format>
#include <utility>

namespace vw::client {
namespace {

void write(const FrameTally& frames, double seconds) {
    const auto heat = NSProcessInfo.processInfo.thermalState;
    StartupLog::write(std::format(
        "Last {:.0f} seconds: {:.1f} Hz, {} frames, {} missed, longest wait {:.0f} ms{}", seconds,
        frames.refresh_hz(), frames.frame_count(), frames.missed_count(),
        frames.longest_gap() * 1000.0, heat >= NSProcessInfoThermalStateSerious ? ", hot" : ""));
}

}  // namespace

void SmoothnessLog::add(double shown_at) {
    if (frames_.frame_count() == 0) {
        started_at_ = shown_at;
    }
    shown_at_ = shown_at;
    frames_.add_frame(shown_at, 0.0);
    const auto seconds = shown_at - started_at_;
    if (seconds < (is_first_ ? 20.0 : 60.0)) {
        return;
    }
    is_first_ = false;
    // Adding up and writing take longer than a frame may wait.
    const auto frames = std::exchange(frames_, {});
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{
      write(frames, seconds);
    });
}

void SmoothnessLog::finish() {
    const auto frames = std::exchange(frames_, {});
    if (frames.frame_count() > 1) {
        write(frames, shown_at_ - started_at_);
    }
}

}  // namespace vw::client
