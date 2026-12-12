#include <VWClientCore/World/PersonMotion.hpp>

#include <VWClientCore/Body/BodyMath.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

using body::length;

/// Until their own news tells how often it comes.
constexpr double kFirstDelaySeconds = 0.15;
/// News that comes later than this is not waited for. A guess is better then.
constexpr double kMostLateSeconds = 0.25;
constexpr double kMostDelaySeconds = 1.0;
/// Further from the wanted moment than this, it jumps instead of catching up.
constexpr double kLostSeconds = 1.5;
/// Speed is measured over this much of the path.
constexpr double kMomentSeconds = 0.01;
/// A smaller difference is not worth making up for.
constexpr float kSeenMetres = 0.0005F;
constexpr float kSeenMetresPerSecond = 0.005F;

}  // namespace

void PersonMotion::hear(const PersonPath::Spot& spot, double server_now) {
    if (path_.is_empty()) {
        path_.add(spot);
        shown_at_ = server_now - kFirstDelaySeconds;
        return;
    }
    // Most of it was heard before, and the rest takes some work.
    if (!path_.is_news(spot)) {
        return;
    }
    const auto newest = path_.newest();
    const auto place_before = path_.place_at(shown_at_);
    const auto speed_before = path_speed();
    if (path_.add(spot) == PersonPath::News::Jumped) {
        error_ = {};
        return;
    }
    if (path_.newest() > newest) {
        learn_delay(server_now);
    }
    const auto off = place_before - path_.place_at(shown_at_);
    const auto speed_off = speed_before - path_speed();
    if (length(off) > kSeenMetres || length(speed_off) > kSeenMetresPerSecond) {
        error_.begin(error_.metres() + off, error_.metres_per_second() + speed_off);
    }
}

void PersonMotion::advance(float seconds, double server_now) {
    error_.advance(seconds);
    const auto late_by = server_now - wanted_delay() - shown_at_;
    if (std::abs(late_by) > kLostSeconds) {
        shown_at_ += late_by;
        return;
    }
    // Nobody sees people walk a tenth faster or slower.
    shown_at_ += seconds * (1.0 + std::clamp(late_by, -0.12, 0.08));
    path_.forget_before(shown_at_);
}

void PersonMotion::learn_delay(double server_now) {
    const auto gap = path_.newest_gap();
    usual_gap_ = usual_gap_ == 0.0 ? gap : std::lerp(usual_gap_, gap, 0.2);
    const auto needed = server_now - path_.newest() + gap;
    needed_.add(-std::min({needed, 2.0 * usual_gap_ + kMostLateSeconds, kMostDelaySeconds}), server_now);
}

double PersonMotion::wanted_delay() const {
    return needed_.is_empty() ? kFirstDelaySeconds
                              : PersonPath::kSmoothSeconds / 2.0 - needed_.value();
}

avatar::Vector3 PersonMotion::path_speed() const {
    return (path_.place_at(shown_at_) - path_.place_at(shown_at_ - kMomentSeconds)) *
           static_cast<float>(1.0 / kMomentSeconds);
}

}  // namespace vw::client
