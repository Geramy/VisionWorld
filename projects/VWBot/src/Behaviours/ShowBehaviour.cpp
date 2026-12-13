#include <VWBot/Behaviours/ShowBehaviour.hpp>

#include <VWBot/Crowd/Showcase.hpp>

#include <algorithm>
#include <cmath>

namespace vw::bot {
namespace {

constexpr float kMetresPerSecond = 1.4F;
/// Nobody stops all at once.
constexpr float kSlowsDownPerSecond = 1.5F;
constexpr float kSlowestMetresPerSecond = 0.3F;
constexpr float kThereMetres = 0.1F;
/// Somebody put them elsewhere.
constexpr float kAwayMetres = 0.5F;

}  // namespace

wire::Vec3 ShowBehaviour::do_step(float seconds) {
    const auto spot = Showcase::spot(number_);
    const auto x = spot.x() - here_.x();
    const auto z = spot.z() - here_.z();
    const auto left = std::hypot(x, z);
    is_there_ = left < (is_there_ ? kAwayMetres : kThereMetres);
    if (is_there_) {
        return {};
    }
    const auto speed = std::clamp(kSlowsDownPerSecond * left, kSlowestMetresPerSecond, kMetresPerSecond);
    const auto share = std::min(speed * seconds / left, 1.0F);
    return {x * share, 0.0F, z * share};
}

std::optional<float> ShowBehaviour::do_yaw() const {
    return is_there_ ? std::optional{Showcase::yaw(number_)} : std::nullopt;
}

}  // namespace vw::bot
