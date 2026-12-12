#include <VWClientCore/Movement/ViewHeight.hpp>

#include <algorithm>

namespace vw::client {
namespace {

/// At most this far from the ground, so that it never comes close to the eyes.
constexpr float kFarthestMetres = 0.35F;

/// `distance` while it is small, and never more than `most`.
float limited(float distance, float most) {
    const auto share = distance / most;
    return distance / std::sqrt(std::sqrt(1.0F + share * share * share * share));
}

}  // namespace

void ViewHeight::put(float height) {
    height_ = height;
    wanted_ = height;
    rising_ = 0.0F;
    climbing_ = 0.0F;
}

void ViewHeight::follow(float feet, float even, float scale, float seconds) {
    if (seconds <= 0.0F) {
        return;
    }
    const auto most = kFarthestMetres * scale;
    const auto wanted = feet + limited(even - feet, most);
    // On a long slope the view climbs along, so it does not fall behind.
    constexpr float kFastestClimb = 5.0F;
    constexpr float kSmoothSeconds = 0.5F;
    const auto climb = std::clamp((wanted - wanted_) / seconds, -kFastestClimb, kFastestClimb);
    climbing_ = std::lerp(climbing_, climb, 1.0F - std::exp(-seconds / kSmoothSeconds));
    wanted_ = wanted;

    // A spring that comes to rest as fast as possible without swinging.
    constexpr float kStiffness = 4.0F;
    const auto away = height_ - (wanted - climbing_ * seconds);
    const auto push = (rising_ - climbing_ + kStiffness * away) * seconds;
    const auto fade = std::exp(-kStiffness * seconds);
    height_ = std::max(wanted + (away + push) * fade, feet - 1.2F * most);
    rising_ = climbing_ + (rising_ - climbing_ - kStiffness * push) * fade;
}

void ViewHeight::fly(float height, float metres_per_second) {
    // The knees take most of the landing.
    constexpr float kFelt = 0.3F;
    height_ = height;
    rising_ = kFelt * metres_per_second;
}

}  // namespace vw::client
