#include <VWBot/Behaviours/WanderBehaviour.hpp>

#include <cmath>
#include <numbers>

namespace vw::bot {

wire::Vec3 WanderBehaviour::do_step(float seconds) {
    seconds_left_ -= seconds;
    if (seconds_left_ <= 0.0F) {
        choose_direction();
    }

    const auto distance = kSpeedMetresPerSecond * seconds;
    const wire::Vec3 ahead{distance * std::cos(heading_), 0.0F, distance * std::sin(heading_)};
    const auto after = std::hypot(from_start_x_ + ahead.x(), from_start_z_ + ahead.z());
    if (after > kMaxDistanceMetres && after > std::hypot(from_start_x_, from_start_z_)) {
        heading_ = std::atan2(-from_start_z_, -from_start_x_);
        return {distance * std::cos(heading_), 0.0F, distance * std::sin(heading_)};
    }
    return ahead;
}

void WanderBehaviour::do_went(const wire::Vec3& offset) {
    from_start_x_ += offset.x();
    from_start_z_ += offset.z();
}

void WanderBehaviour::choose_direction() {
    constexpr auto kPi = std::numbers::pi_v<float>;
    heading_ = std::uniform_real_distribution{-kPi, kPi}(random_);
    seconds_left_ = std::uniform_real_distribution{2.0F, 8.0F}(random_);
}

}  // namespace vw::bot
