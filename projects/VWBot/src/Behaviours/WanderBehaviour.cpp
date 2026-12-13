#include <VWBot/Behaviours/WanderBehaviour.hpp>

#include <VWBot/Crowd/Showcase.hpp>

#include <algorithm>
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
    const auto before = std::hypot(here_.x(), here_.z());
    const auto after = std::hypot(here_.x() + ahead.x(), here_.z() + ahead.z());
    const bool is_too_far = after > kMaxDistanceMetres && after > before;
    const bool is_at_start = before < std::min(nearest_metres_, Showcase::kFrontMetres);
    const bool is_too_near = is_at_start || (after < nearest_metres_ && after < before);
    if (is_too_far || is_too_near) {
        constexpr auto kWest = std::numbers::pi_v<float>;
        const auto out = std::atan2(here_.z(), here_.x());
        heading_ = is_too_far ? out + std::numbers::pi_v<float> : before < Showcase::kFrontMetres ? kWest : out;
        return {distance * std::cos(heading_), 0.0F, distance * std::sin(heading_)};
    }
    return ahead;
}

void WanderBehaviour::choose_direction() {
    constexpr auto kPi = std::numbers::pi_v<float>;
    heading_ = std::uniform_real_distribution{-kPi, kPi}(random_);
    seconds_left_ = std::uniform_real_distribution{2.0F, 8.0F}(random_);
}

}  // namespace vw::bot
