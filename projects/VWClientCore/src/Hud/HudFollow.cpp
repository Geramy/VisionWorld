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
/// Who looks down at the row moves the head with the eyes, and it must not run away then, so it
/// is slower. At most it is as far off as still shows all of it.
constexpr Manner kUpAndDown{.rest = 7 * kDegree, .most = 14 * kDegree, .stiffness = 3.0F};

float turn_between(float to, float from) {
    return std::remainder(to - from, 2.0F * std::numbers::pi_v<float>);
}

}  // namespace

void HudFollow::update(const HeadPose& head, float seconds) {
    if (!std::exchange(has_begun_, true)) {
        yaw_.jump_to(head.yaw);
        pitch_.jump_to(head.pitch);
        return;
    }
    const auto follow = [&](Spring& spring, float error, const Manner& manner) {
        spring.follow(error, manner.rest, manner.most, manner.stiffness, seconds);
    };
    follow(yaw_, turn_between(head.yaw, yaw_.angle()), kAside);
    follow(pitch_, head.pitch - pitch_.angle(), kUpAndDown);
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
    remaining = std::clamp(remaining, -most, most);
    angle_ += error + remaining;
}

}  // namespace vw::client
