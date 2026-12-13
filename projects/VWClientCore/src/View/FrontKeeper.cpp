#include <VWClientCore/View/FrontKeeper.hpp>

#include <cmath>
#include <numbers>
#include <utility>

namespace vw::client {
namespace {

constexpr float kDegree = std::numbers::pi_v<float> / 180.0F;

}  // namespace

bool FrontKeeper::update(const wire::Vec3& middle, const HeadPose& head, bool is_in_use,
                         float seconds) {
    rest_.update(head.yaw, seconds);
    const auto place = PagePlace::of(middle, head);
    const bool is_new = !has_been_in_front_ && tries_ < kTries;
    const bool is_seen = place.is_before((is_new ? kOpensWithinDegrees : kOutOfViewDegrees) * kDegree);
    if (has_moved(middle) || is_in_use || is_seen) {
        has_been_in_front_ |= is_seen;
        tries_ = is_seen ? 0 : tries_;
        seconds_outside_ = 0.0F;
        return false;
    }
    seconds_outside_ += seconds;
    const auto patience = has_been_in_front_ ? kPatienceSeconds : 0.0F;
    if (seconds_outside_ < patience || !rest_.is_long() || tries_ >= kTries) {
        return false;
    }
    ++tries_;
    has_been_in_front_ = false;
    seconds_outside_ = 0.0F;
    middle_.reset();
    return true;
}

/// Somebody is moving it, or it has just come.
bool FrontKeeper::has_moved(const wire::Vec3& middle) {
    constexpr float kStillMetres = 0.01F;
    const auto before = std::exchange(middle_, middle);
    return !before || std::hypot(middle.x() - before->x(), middle.y() - before->y(),
                                 middle.z() - before->z()) > kStillMetres;
}

void FrontKeeper::Rest::update(float yaw, float seconds) {
    constexpr float kSameWay = 3 * kDegree;
    if (!yaw_ || std::abs(std::remainder(yaw - *yaw_, 360 * kDegree)) > kSameWay) {
        yaw_ = yaw;
        seconds_ = 0.0F;
        return;
    }
    seconds_ += seconds;
}

}  // namespace vw::client
