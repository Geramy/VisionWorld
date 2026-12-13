#include <VWClientCore/Timing/SpareTime.hpp>

#include <algorithm>

namespace vw::client {
namespace {

/// A single slow picture says nothing, half a second of them does.
constexpr double kNewest = 0.03;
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
    if (load_ > (is_short_ ? kEnough : kTooMuch)) {
        calm_since_ = shown_at;
        if (!is_short_) {
            run_short();
        }
    } else if (is_short_ && shown_at - calm_since_ >= calm_needed_) {
        is_short_ = false;
        back_at_ = shown_at;
    }
}

void SpareTime::add_gpu(double seconds) {
    load_ += (seconds / period_ - load_) * kNewest;
}

void SpareTime::run_short() {
    is_short_ = true;
    const bool was_a_mistake = back_at_ > 0.0 && shown_at_ - back_at_ < kTrial;
    calm_needed_ = was_a_mistake ? std::min(calm_needed_ * 2.0, kLongestCalm) : kShortestCalm;
}

}  // namespace vw::client
