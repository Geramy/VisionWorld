#include <VWClient/Debug/FrameMeter.hpp>

#include <VWClient/Debug/StartupLog.hpp>

#import <QuartzCore/QuartzCore.h>

#include <sys/utsname.h>

#include <format>

namespace vw::client {
namespace {

/// Everyone has arrived, and startup.log has its first line about usual pictures.
constexpr double kWaitSeconds = 21.0;
/// Long enough to read what comes.
constexpr double kWarningSeconds = 7.0;
constexpr double kThanksSeconds = 5.0;
/// The chip changes its pace only after a while.
constexpr double kChangeSeconds = 1.0;
constexpr double kTurnSeconds = kChangeSeconds + 5.0;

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

/// How many the chip fills, which is less than the size of the picture when the edges are coarser.
std::size_t pixels_of(cp_drawable_t drawable) {
    id<MTLTexture> picture = cp_drawable_get_color_texture(drawable, 0);
    const auto eyes = cp_drawable_get_view_count(drawable);
    if (cp_drawable_get_rasterization_rate_map_count(drawable) == 0) {
        return picture.width * picture.height * eyes;
    }
    id<MTLRasterizationRateMap> rates = cp_drawable_get_rasterization_rate_map(drawable, 0);
    std::size_t pixels = 0;
    for (NSUInteger layer = 0; layer < rates.layerCount; ++layer) {
        const auto size = [rates physicalSizeForLayer:layer];
        pixels += size.width * size.height;
    }
    return pixels;
}

void save(const std::string& text) {
    NSURL* folder = [NSFileManager.defaultManager URLsForDirectory:NSDocumentDirectory
                                                         inDomains:NSUserDomainMask]
                        .firstObject;
    [@(text.c_str()) writeToURL:[folder URLByAppendingPathComponent:@"frame-times.txt"]
                     atomically:YES
                       encoding:NSUTF8StringEncoding
                          error:nil];
}

std::string about_the_run(std::size_t people) {
    utsname machine{};
    uname(&machine);
    return std::format("{}, {}, {} other people\n", machine.machine,
                       NSProcessInfo.processInfo.operatingSystemVersionString.UTF8String, people);
}

}  // namespace

FrameMeter::FrameMeter(MeterNews& news)
    : news_(news), is_on_([NSUserDefaults.standardUserDefaults boolForKey:@"MeasureFrames"]) {}

void FrameMeter::apply_to(WorldMoment& moment) const {
    if (!is_measuring()) {
        return;
    }
    const auto& part = this->part();
    const bool has_details = part.has_fine_details.value_or(moment.parts.has(FramePart::FineDetails));
    moment.parts = has_details ? part.parts : part.parts.without(FramePart::FineDetails);
    moment.painted = part.painted;
    moment.sees_own_body = part.has_own_body;
    if (part.is_dark) {
        moment.darkness = 1.0F;
    }
    if (part.reads_settings) {
        [NSNotificationCenter.defaultCenter postNotificationName:NSUserDefaultsDidChangeNotification
                                                          object:NSUserDefaults.standardUserDefaults];
    }
}

void FrameMeter::start_work() {
    working_since_ = CACurrentMediaTime();
}

void FrameMeter::stop_work() {
    worked_ += CACurrentMediaTime() - working_since_;
}

void FrameMeter::watch(id<MTLCommandBuffer> commands, cp_drawable_t drawable) {
    if (!is_settled(CACurrentMediaTime())) {
        return;
    }
    const auto timing = cp_drawable_get_frame_timing(drawable);
    const auto deadline = cp_time_to_cf_time_interval(cp_frame_timing_get_rendering_deadline(timing));
    const auto shown_at = cp_time_to_cf_time_interval(cp_frame_timing_get_presentation_time(timing));
    const auto pixels = pixels_of(drawable);
    const auto shared = shared_;
    const auto place = turn_ - 1;
    [commands addCompletedHandler:^(id<MTLCommandBuffer> done) {
      const std::lock_guard lock{shared->mutex};
      auto& result = shared->results[place];
      result.pixels = pixels;
      result.tally.add_gpu(done.GPUEndTime - done.GPUStartTime, deadline - done.GPUEndTime);
      if (done.GPUEndTime > shown_at) {
          result.tally.add_unseen();
      }
    }];
}

void FrameMeter::end_frame(cp_frame_timing_t timing, std::size_t people) {
    const auto worked = worked_;
    worked_ = 0.0;
    const auto now = CACurrentMediaTime();
    keep_informed(now);
    if (!is_on_) {
        return;
    }
    if (turn_started_at_ == 0.0) {
        turn_started_at_ = now;
    }
    if (is_settled(now)) {
        const std::lock_guard lock{shared_->mutex};
        shared_->results[turn_ - 1].tally.add_frame(
            cp_time_to_cf_time_interval(cp_frame_timing_get_presentation_time(timing)), worked);
    }
    if (now - turn_started_at_ < (turn_ == 0 ? kWaitSeconds : kTurnSeconds)) {
        return;
    }
    if (turn_ > 0) {
        {
            const std::lock_guard lock{shared_->mutex};
            shared_->results[turn_ - 1].heat = NSProcessInfo.processInfo.thermalState;
        }
        // At once, so that nothing is lost when the player leaves early.
        StartupLog::write(report(turn_));
    }
    if (turn_ < kTurns) {
        start_turn(turn_ + 1, now);
        return;
    }
    is_on_ = false;
    ended_at_ = now;
    auto text = about_the_run(people);
    for (std::size_t turn = 1; turn <= kTurns; ++turn) {
        text += report(turn) + '\n';
    }
    save(text + "Done\n");
    StartupLog::write("Frame times are ready");
}

void FrameMeter::keep_informed(double now) {
    if (is_on_) {
        // It stays until the end, so the first and the last pictures are alike.
        if (turn_ == 0 && turn_started_at_ > 0.0 && now - turn_started_at_ > kWaitSeconds - kWarningSeconds) {
            news_.words = "Measuring for two and a half minutes. Look straight ahead. Colours will go, and twice it gets dark.";
        }
    } else if (ended_at_ > 0.0) {
        const bool is_old = now - ended_at_ > kThanksSeconds;
        news_.words = is_old ? nullptr : "Measuring is over. Thank you.";
        ended_at_ = is_old ? 0.0 : ended_at_;
    }
}

bool FrameMeter::is_settled(double now) const {
    return is_measuring() && now - turn_started_at_ >= kChangeSeconds;
}

void FrameMeter::start_turn(std::size_t turn, double now) {
    turn_ = turn;
    turn_started_at_ = now;
}

std::string FrameMeter::report(std::size_t turn) const {
    const std::lock_guard lock{shared_->mutex};
    const auto& result = shared_->results[turn - 1];
    return std::format("{:<27} {:.2f} million pixels, {}, {} | to spare half {:.2f}, 5% {:.2f} ms", part_of(turn).name,
                       static_cast<double>(result.pixels) / 1e6, heat_of(result.heat), result.tally.summary(),
                       result.tally.spare_seconds(0.5) * 1e3, result.tally.spare_seconds(0.05) * 1e3);
}

}  // namespace vw::client
