#include <VWClientCore/Hud/HudFollow.hpp>

#include <VWClientCore/Hud/HudSpots.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace vw::client {
namespace {

constexpr auto kDegree = HudSpots::kDegree;

/// How the row comes after the head in one direction.
struct Manner {
    /// A turn that moves nothing.
    float rest;
    /// Even in a quick turn.
    float most;
    float stiffness;
};

constexpr Manner kAside{.rest = 8 * kDegree, .most = 32 * kDegree, .stiffness = 5.0F};
constexpr Manner kUpAndDown{.rest = 7 * kDegree, .most = 14 * kDegree, .stiffness = 3.0F};
/// Who looks down at the row brings the head along, and must get there. So it waits until the head
/// is far below it, as that of somebody who looks at their feet.
constexpr Manner kTowardsIt{.rest = 38 * kDegree, .most = 44 * kDegree, .stiffness = 3.0F};

/// While they are held. The head may point right at them, and beyond.
constexpr Manner kHeldAside{.rest = 22 * kDegree, .most = 32 * kDegree, .stiffness = 5.0F};

/// Who holds the head higher or lower than this when the world opens lies down, and has their own
/// level until they get up.
constexpr float kLies = 35 * kDegree;
constexpr float kIsUp = 15 * kDegree;

float turn_between(float to, float from) {
    return std::remainder(to - from, 2.0F * std::numbers::pi_v<float>);
}

}  // namespace

void HudFollow::update(const HeadPose& head, float seconds, bool is_held) {
    if (!std::exchange(has_begun_, true)) {
        level_ = std::abs(head.pitch) > kLies ? head.pitch : 0.0F;
        yaw_.jump_to(head.yaw);
        pitch_.jump_to(level_);
        return;
    }
    level_ = std::abs(head.pitch) < kIsUp ? 0.0F : level_;
    const auto follow = [&](Spring& spring, float error, const Manner& manner) {
        spring.follow(error, manner.rest, manner.most, manner.stiffness, seconds);
    };
    follow(yaw_, turn_between(head.yaw, yaw_.angle()), is_held ? kHeldAside : kAside);

    const auto up = head.pitch - pitch_.angle();
    const auto below_rest = head.pitch - std::min(pitch_.angle(), level_);
    is_far_below_ = is_far_below_ ? up < 0.0F : below_rest < -kTowardsIt.rest;
    if (is_far_below_) {
        follow(pitch_, up, kTowardsIt);
    } else if (up >= 0.0F) {
        follow(pitch_, up, kUpAndDown);
    } else if (const auto above_level = pitch_.angle() - level_; above_level > 0.0F) {
        // Back from looking up, but no further.
        follow(pitch_, std::max(up, -above_level), kUpAndDown);
    } else {
        pitch_.jump_to(pitch_.angle());
    }
}

HudFollow::Way HudFollow::way() const {
    return {yaw_.angle(), pitch_.angle()};
}

void HudFollow::Spring::jump_to(float angle) {
    *this = {};
    angle_ = angle;
}

void HudFollow::Spring::follow(float error, float rest, float most, float stiffness,
                               float seconds) {
    // Comes as fast as it can without swinging past.
    constexpr float kArrived = 0.2F * kDegree;
    constexpr float kTightenPerSecond = 40 * kDegree;
    most_ = std::max(most, most_ - kTightenPerSecond * seconds);
    is_moving_ = is_moving_ ? std::abs(error) > kArrived || std::abs(speed_) > kArrived
                            : std::abs(error) > rest;
    if (!is_moving_) {
        speed_ = 0.0F;
        return;
    }
    const auto left = std::exp(-stiffness * seconds);
    const auto push = (speed_ - stiffness * error) * seconds;
    auto remaining = (-error + push) * left;
    speed_ = (speed_ - stiffness * push) * left;
    remaining = std::clamp(remaining, -most_, most_);
    angle_ += error + remaining;
}

}  // namespace vw::client
