#include <VWClientCore/World/ForwardWalk.hpp>

#include <VWClientCore/Body/BodyMath.hpp>

#include <algorithm>

namespace vw::client {
namespace {

using avatar::Vector3;
using body::dot;
using body::length;

/// Slower than this they stand, and keep the direction they had.
constexpr float kStandingMetresPerSecond = 0.05F;
/// The share of their speed that may go into getting back to the right place.
constexpr float kCatchUpShare = 0.5F;
/// How fast somebody who stands gets there. Nobody sees that.
constexpr float kCreepMetresPerSecond = 0.02F;
/// Further off than this they were put elsewhere.
constexpr float kPutElsewhereMetres = 1.0F;
constexpr float kSeenMetres = 0.001F;

Vector3 direction(const Vector3& speed, const Vector3& before) {
    const Vector3 level{speed.x, 0.0F, speed.z};
    const auto much = length(level);
    return much < kStandingMetresPerSecond ? before : level * (1.0F / much);
}

}  // namespace

Vector3 ForwardWalk::next(const Vector3& wanted, const Vector3& speed, float seconds) {
    way_ = direction(speed, way_);
    if (!shown_ || seconds <= 0.0F) {
        shown_ = shown_.value_or(wanted);
        return *shown_;
    }
    if (const auto left = length(ahead_); left > 0.0F) {
        const auto less = (kCatchUpShare * length(speed) + kCreepMetresPerSecond) * seconds;
        ahead_ = ahead_ * (1.0F - std::min(less / left, 1.0F));
    }
    const auto back_in = [this](const Vector3& step) {
        // Who truly turned round goes against only one of the two.
        return std::min(-dot(step, way_), -dot(step, shown_way_));
    };
    auto step = wanted + ahead_ - *shown_;
    if (length(wanted - *shown_) > kPutElsewhereMetres) {
        ahead_ = {};
        step = wanted - *shown_;
        steps_back_ += back_in(step) > kSeenMetres ? 1 : 0;
    } else if (const auto back = back_in(step) - kCreepMetresPerSecond * seconds; back > 0.0F) {
        const auto stay = way_ * back;
        ahead_ = ahead_ + stay;
        step = step + stay;
        steps_back_ += back_in(step) > kSeenMetres ? 1 : 0;
    }
    shown_way_ = direction(step * (1.0F / seconds), shown_way_);
    shown_ = *shown_ + step;
    return *shown_;
}

void ForwardWalk::carry(const SceneMove& move) {
    if (shown_) {
        shown_ = move(*shown_);
    }
}

}  // namespace vw::client
