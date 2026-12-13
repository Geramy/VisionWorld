#include <VWClientCore/Hud/HudFollow.hpp>

#include <VWClientCore/Hud/HudSpots.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace vw::client {
namespace {

constexpr auto kDegree = HudSpots::kDegree;

/// A turn of the head that moves nothing, for a player who looks ahead.
constexpr float kSmallTurn = 8 * kDegree;
/// For one who looks down at the row. Its ends are 12 degrees from its middle.
constexpr float kWideTurn = 20 * kDegree;
/// Heads hang a little forward by themselves; looking at the row begins below that.
constexpr float kAheadPitch = -5 * kDegree;
constexpr float kRowPitch = -15 * kDegree;
/// Even in a quick turn.
constexpr float kFurthestAside = 32 * kDegree;

/// Who looks up higher than this for a while lies back, or looks at the sky for long.
constexpr float kLyingPitch = 25 * kDegree;
constexpr float kLyingAfterSeconds = 2.0F;
/// Who looks lower than this has got up.
constexpr float kUprightPitch = 4 * kDegree;
constexpr float kUprightAfterSeconds = 0.4F;

constexpr float kSmallNod = 6 * kDegree;
/// Someone who lies and looks lower than this for long has found another way to lie. It is
/// slow, as looking at the row is the same for a while.
constexpr float kLongNod = 12 * kDegree;
constexpr float kSettlingSpeed = 1 * kDegree;
/// Things no longer rise in the view when one looks further down than this.
constexpr float kLowestLook = 26 * kDegree;
constexpr float kFurthestUp = std::numbers::pi_v<float>;

float turn_between(float to, float from) {
    return std::remainder(to - from, 2.0F * std::numbers::pi_v<float>);
}

}  // namespace

void HudFollow::update(const HeadPose& head, float seconds) {
    if (!std::exchange(has_begun_, true)) {
        lies_back_ = head.pitch > kLyingPitch;
        yaw_.jump_to(head.yaw);
        horizon_ = lies_back_ ? head.pitch : 0.0F;
        pitch_.jump_to(std::min(head.pitch + kLowestLook, horizon_));
        return;
    }
    watch_lying(head.pitch, seconds);
    move_horizon(head.pitch, seconds);
    const auto above_horizon = head.pitch - pitch_.angle();
    const auto down = std::clamp((above_horizon - kAheadPitch) / (kRowPitch - kAheadPitch), 0.0F, 1.0F);
    yaw_.follow(turn_between(head.yaw, yaw_.angle()), std::lerp(kSmallTurn, kWideTurn, down),
                kFurthestAside, seconds);
    pitch_.follow(std::min(head.pitch + kLowestLook, horizon_) - pitch_.angle(), 0.5F * kDegree, kFurthestUp, seconds);
}

void HudFollow::watch_lying(float pitch, float seconds) {
    const bool seems_changed = lies_back_ ? pitch < kUprightPitch : pitch > kLyingPitch;
    seconds_changed_ = seems_changed ? seconds_changed_ + seconds : 0.0F;
    if (seconds_changed_ > (lies_back_ ? kUprightAfterSeconds : kLyingAfterSeconds)) {
        lies_back_ = !lies_back_;
        seconds_changed_ = 0.0F;
    }
}

void HudFollow::move_horizon(float pitch, float seconds) {
    if (!lies_back_) {
        horizon_ = 0.0F;
    } else if (pitch > horizon_ + kSmallNod || horizon_ == 0.0F) {
        horizon_ = pitch;
    } else if (pitch < horizon_ - kLongNod) {
        horizon_ -= kSettlingSpeed * seconds;
    }
}

HudFollow::Way HudFollow::way() const {
    return {yaw_.angle(), pitch_.angle()};
}

void HudFollow::Spring::jump_to(float angle) {
    *this = {};
    angle_ = angle;
}

void HudFollow::Spring::follow(float error, float rest, float most, float seconds) {
    // Comes as fast as it can without swinging past.
    constexpr float kStiffness = 5.0F;
    constexpr float kArrived = 0.2F * kDegree;
    is_moving_ = is_moving_ ? std::abs(error) > kArrived || std::abs(speed_) > kArrived
                            : std::abs(error) > rest;
    if (!is_moving_) {
        speed_ = 0.0F;
        return;
    }
    const auto left = std::exp(-kStiffness * seconds);
    const auto push = (speed_ - kStiffness * error) * seconds;
    auto remaining = (-error + push) * left;
    speed_ = (speed_ - kStiffness * push) * left;
    remaining = std::clamp(remaining, -most, most);
    angle_ += error + remaining;
}

}  // namespace vw::client
