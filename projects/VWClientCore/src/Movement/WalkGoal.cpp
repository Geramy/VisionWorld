#include <VWClientCore/Movement/WalkGoal.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <cmath>

namespace vw::client {

WalkGoal WalkGoal::of(const Target& target, const Sightline& look, float head_yaw,
                      const wire::WorldPosition& origin) {
    /// Metres along for each metre of the look. Steeper ones have no clear way.
    constexpr float kLevelShare = 0.3F;
    const auto eyes = look.at(0.0F);
    const auto ahead = look.at(1.0F);
    const auto x = ahead.x() - eyes.x();
    const auto z = ahead.z() - eyes.z();
    WalkGoal goal{.yaw = std::hypot(x, z) < kLevelShare ? head_yaw : std::atan2(-x, -z),
                  .player = target.player};
    if (!target.abilities.empty()) {
        const auto place = offset_between(origin, target.place);
        goal.place = {place.x(), place.z()};
    }
    return goal;
}

}  // namespace vw::client
