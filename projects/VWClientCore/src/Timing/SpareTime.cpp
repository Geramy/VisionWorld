#include <VWClientCore/Timing/SpareTime.hpp>

#include <algorithm>

namespace vw::client {
namespace {

/// A few late pictures say nothing, a fifth of a second of nothing else does.
constexpr double kNewest = 0.01;
/// Whoever worked for less of the time between two pictures is not the reason that one is late.
constexpr double kBusy = 0.5;
/// The details were too much if it took no longer than this to run short again.
constexpr double kTrial = 30.0;

}  // namespace

void SpareTime::add_frame(double shown_at) {
    const auto gap = shown_at - shown_at_;
    shown_at_ = shown_at;
    if (gap <= 0.0 || gap > 1.0) {
        calm_since_ = shown_at;
        return;
    }
    // A picture left out must not count as a slower headset.
    period_ += (gap - period_) * (gap < period_ ? 0.2 : 0.002);
    if (late_ > (is_short_ ? kEnough : kTooMuch)) {
        calm_since_ = shown_at;
        if (!is_short_) {
            run_short();
        }
    } else if (is_short_ && shown_at - calm_since_ >= calm_needed_) {
        is_short_ = false;
        back_at_ = shown_at;
    }
}

void SpareTime::add_picture(double gpu_seconds, double spare_seconds) {
    const bool is_late = spare_seconds < 0.0 && gpu_seconds > kBusy * period_;
    late_ += ((is_late ? 1.0 : 0.0) - late_) * kNewest;
}

void SpareTime::run_short() {
    is_short_ = true;
    const bool was_a_mistake = back_at_ > 0.0 && shown_at_ - back_at_ < kTrial;
    calm_needed_ = was_a_mistake ? std::min(calm_needed_ * 2.0, kLongestCalm) : kShortestCalm;
}

}  // namespace vw::client
