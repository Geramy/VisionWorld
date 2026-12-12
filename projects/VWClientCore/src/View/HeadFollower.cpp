#include <VWClientCore/View/HeadFollower.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

/// The same direction as `yaw`, less than half a turn from `near`.
float nearest_turn(float yaw, float near) {
    return near + std::remainder(yaw - near, 2.0F * std::numbers::pi_v<float>);
}

/// Closer and slower than this, nobody sees that it stops.
template <std::size_t kParts>
bool has_arrived(const Glide<kParts>& glide, const typename Glide<kParts>::Value& target,
                 float close, float slow) {
    return glide.distance_to(target) < close && glide.speed() < slow;
}

}  // namespace

HeadFollower::HeadFollower(const Settings& settings)
    : settings_(settings), direction_(settings.glide_seconds), centre_(settings.glide_seconds) {}

const FollowedPlace& HeadFollower::follow(const HeadPose& head, float seconds) {
    turn(head, seconds);
    carry(head, seconds);
    has_begun_ = true;

    const auto [yaw, pitch] = direction_.value();
    const auto [x, y, z] = centre_.value();
    const auto level = settings_.metres * std::cos(pitch);
    place_ = {x - level * std::sin(yaw), y + settings_.metres * std::sin(pitch),
              z - level * std::cos(yaw), yaw, pitch};
    return place_;
}

void HeadFollower::turn(const HeadPose& head, float seconds) {
    const auto [yaw, pitch] = direction_.value();
    const auto seen = [&](float yaw_from_head, float pitch_from_head) {
        return Glide<2>::Value{
            nearest_turn(head.yaw + yaw_from_head, yaw),
            std::clamp(head.pitch + pitch_from_head, settings_.lowest, settings_.highest)};
    };
    const auto rest = seen(settings_.yaw, settings_.pitch);
    if (!has_begun_) {
        direction_.put(rest);
        return;
    }
    constexpr float kClose = 0.009F;
    constexpr float kSlow = 0.03F;
    constexpr float kWorthwhile = 0.05F;
    const auto still = seen(settings_.still_yaw, settings_.still_pitch);
    if (is_turning_) {
        is_turning_ = !has_arrived(direction_, rest, kClose, kSlow);
    } else {
        is_turning_ = direction_.distance_to(still) > settings_.still_radius &&
                      direction_.distance_to(rest) > kWorthwhile;
    }
    if (is_turning_) {
        direction_.move_to(rest, seconds);
    } else {
        direction_.put({yaw, pitch});
    }
}

void HeadFollower::carry(const HeadPose& head, float seconds) {
    const Glide<3>::Value target{head.x, head.y, head.z};
    if (!has_begun_) {
        centre_.put(target);
        return;
    }
    constexpr float kClose = 0.005F;
    constexpr float kSlow = 0.02F;
    is_carried_ = is_carried_ ? !has_arrived(centre_, target, kClose, kSlow)
                              : centre_.distance_to(target) > settings_.still_metres;
    if (is_carried_) {
        centre_.move_to(target, seconds);
    } else {
        centre_.put(centre_.value());
    }
}

}  // namespace vw::client
