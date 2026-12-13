#include <VWClientCore/Movement/Momentum.hpp>

#include <algorithm>

namespace vw::client {

void Momentum::turn(float angle) {
    const auto c = std::cos(angle);
    const auto s = std::sin(angle);
    speed_ = {speed_.x * c + speed_.z * s, speed_.z * c - speed_.x * s};
}

void Momentum::change(const Wish& wish, float scale, float seconds) {
    const auto c = std::cos(wish.yaw);
    const auto s = std::sin(wish.yaw);
    const LevelStep wanted{(wish.right * c - wish.forward * s) * wish.metres_per_second,
                           (-wish.right * s - wish.forward * c) * wish.metres_per_second};
    const LevelStep change{wanted.x - speed_.x, wanted.z - speed_.z};
    const auto size = std::hypot(change.x, change.z);
    constexpr float kSmoothSeconds = 0.08F;
    constexpr float kNothing = 0.05F;
    const auto wanted_speed = std::hypot(wanted.x, wanted.z);
    const bool has_stopped = wanted_speed == 0.0F && size < kNothing;
    const auto smooth = has_stopped ? size : size * (1.0F - std::exp(-seconds / kSmoothSeconds));
    const auto limit = seconds * scale *
                       (wanted_speed < metres_per_second() ? kSlowDownPerSecond : kSpeedUpPerSecond);
    const auto share = size > 0.0F ? std::min(smooth, limit) / size : 1.0F;
    speed_ = {speed_.x + change.x * share, speed_.z + change.z * share};
}

}  // namespace vw::client
