#include <VWClientCore/World/FadingError.hpp>

#include <VWClientCore/Body/BodyMath.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {

/// The worse the guess was, the longer it takes to make up for it.
void FadingError::begin(const avatar::Vector3& metres, const avatar::Vector3& metres_per_second) {
    constexpr float kMetresPerSecondSquared = 12.0F;
    const auto seconds = std::sqrt(6.0F * body::length(metres) / kMetresPerSecondSquared);
    metres_ = metres;
    metres_per_second_ = metres_per_second;
    lasts_seconds_ = std::clamp(seconds, 0.2F, 0.7F);
    age_seconds_ = 0.0F;
}

avatar::Vector3 FadingError::metres() const {
    if (age_seconds_ >= lasts_seconds_) {
        return {};
    }
    const auto t = age_seconds_ / lasts_seconds_;
    const auto left = (1.0F - t) * (1.0F - t);
    return metres_ * (left * (1.0F + 2.0F * t)) + metres_per_second_ * (left * age_seconds_);
}

/// How fast metres() changes.
avatar::Vector3 FadingError::metres_per_second() const {
    if (age_seconds_ >= lasts_seconds_) {
        return {};
    }
    const auto t = age_seconds_ / lasts_seconds_;
    return metres_ * (-6.0F * t * (1.0F - t) / lasts_seconds_) +
           metres_per_second_ * ((1.0F - t) * (1.0F - 3.0F * t));
}

}  // namespace vw::client
