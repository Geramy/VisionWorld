#include <VWBot/Behaviours/CircleBehaviour.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace vw::bot {

wire::Vec3 CircleBehaviour::do_step(float seconds) {
    const auto speed = std::min(kSpeedMetresPerSecond, std::sqrt(kMetresPerSecondSquared * radius_));
    const auto next = std::remainder(angle_ + speed * seconds / radius_,
                                     2.0F * std::numbers::pi_v<float>);
    const wire::Vec3 offset{radius_ * (std::cos(next) - std::cos(angle_)), 0.0F,
                            radius_ * (std::sin(next) - std::sin(angle_))};
    angle_ = next;
    return offset;
}

}  // namespace vw::bot
