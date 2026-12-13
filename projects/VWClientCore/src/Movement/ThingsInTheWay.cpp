#include <VWClientCore/Movement/ThingsInTheWay.hpp>
#include <VWPhysics/Walking/PersonSize.hpp>

#include <algorithm>

namespace vw::client {

physics::Mover ThingsInTheWay::mover(float scale) const {
    return {world_, physics::PersonSize{}.scaled(scale), scene_.frame().up()};
}

LevelStep ThingsInTheWay::do_allowed(const wire::Vec3& feet, const LevelStep& step,
                                     float scale) const {
    const auto& frame = scene_.frame();
    const auto wanted = physics::Real3::from(frame.turn_to({step.x, 0.0, step.z}));
    const auto allowed = mover(scale).allowed(place_of(scene_.at(feet)), wanted);
    if (allowed == wanted) {
        // Not changed by a turn there and back.
        return step;
    }
    const auto gone = physics::Real3::from(frame.turn_from(allowed.wide()));
    return {gone.x, gone.z};
}

std::optional<float> ThingsInTheWay::do_floor_at(const wire::Vec3& feet, float land,
                                                 float scale) const {
    const auto down = std::max(feet.y() - land, 0.0F);
    const auto above_feet = mover(scale).floor_at(place_of(scene_.at(feet)), down);
    return above_feet ? std::optional{feet.y() + *above_feet} : std::nullopt;
}

float ThingsInTheWay::do_room_above(const wire::Vec3& feet, float metres, float scale) const {
    return mover(scale).room_above(place_of(scene_.at(feet)), metres);
}

}  // namespace vw::client
