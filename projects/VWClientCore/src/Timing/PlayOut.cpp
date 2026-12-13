#include <VWClientCore/Timing/PlayOut.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

/// Until the news tells how often it comes.
constexpr double kFirstDelaySeconds = 0.15;
/// News that comes later than this is not waited for. A guess is better then.
constexpr double kMostLateSeconds = 0.25;
constexpr double kMostDelaySeconds = 1.0;
/// Further from the wanted moment than this, it jumps instead of catching up.
constexpr double kLostSeconds = 1.5;

}  // namespace

void PlayOut::start(double now) {
    shown_at_ = now - kFirstDelaySeconds;
}

void PlayOut::learn(double newest, double gap, double now) {
    usual_gap_ = usual_gap_ == 0.0 ? gap : std::lerp(usual_gap_, gap, 0.2);
    const auto needed = now - newest + gap;
    needed_.add(-std::min({needed, 2.0 * usual_gap_ + kMostLateSeconds, kMostDelaySeconds}), now);
}

void PlayOut::advance(float seconds, double now, double extra) {
    const auto late_by = now - wanted_delay(extra) - shown_at_;
    if (std::abs(late_by) > kLostSeconds) {
        shown_at_ += late_by;
        return;
    }
    // Nobody sees people move a tenth faster or slower.
    shown_at_ += seconds * (1.0 + std::clamp(late_by, -0.12, 0.08));
}

double PlayOut::wanted_delay(double extra) const {
    return needed_.is_empty() ? kFirstDelaySeconds : extra - needed_.value();
}

}  // namespace vw::client
