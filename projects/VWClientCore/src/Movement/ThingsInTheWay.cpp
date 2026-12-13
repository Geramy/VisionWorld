#include <VWClientCore/Movement/ThingsInTheWay.hpp>
#include <VWPhysics/Walking/Mover.hpp>
#include <VWShared/Globe/Ball.hpp>

#include <algorithm>

namespace vw::client {
namespace {

[[nodiscard]] physics::Mover mover(const physics::WorldState& world, float scale) {
    return {world, physics::PersonSize{}.scaled(scale), {0.0, 1.0, 0.0}};
}

}  // namespace

globe::Place ThingsInTheWay::near_pole(const wire::Vec3& place) {
    return globe::Place::at({static_cast<double>(place.x()),
                             globe::Ball::kRadiusMetres + static_cast<double>(place.y()),
                             static_cast<double>(place.z())});
}

globe::Place ThingsInTheWay::in_physics(const wire::Vec3& place) const {
    const auto here = near_pole(place);
    const auto steps = near_pole(scene_);
    const auto pole = near_pole({});
    return {here.x + steps.x, here.y + steps.y - pole.y, here.z + steps.z};
}

LevelStep ThingsInTheWay::do_allowed(const wire::Vec3& feet, const LevelStep& step,
                                     float scale) const {
    const auto gone = mover(world_, scale).allowed(in_physics(feet), {step.x, 0.0F, step.z});
    return {gone.x, gone.z};
}

std::optional<float> ThingsInTheWay::do_floor_at(const wire::Vec3& feet, float land,
                                                 float scale) const {
    const auto down = std::max(feet.y() - land, 0.0F);
    const auto above_feet = mover(world_, scale).floor_at(in_physics(feet), down);
    return above_feet ? std::optional{feet.y() + *above_feet} : std::nullopt;
}

float ThingsInTheWay::do_room_above(const wire::Vec3& feet, float metres, float scale) const {
    return mover(world_, scale).room_above(in_physics(feet), metres);
}

}  // namespace vw::client
