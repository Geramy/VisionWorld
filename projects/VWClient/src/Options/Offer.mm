#include <VWClient/Options/Offer.hpp>

#include <VWClientCore/Options/HoldMeaning.hpp>
#include <VWClientCore/Options/TargetFinder.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <simd/simd.h>

#include <cmath>
#include <utility>

namespace vw::client {
namespace {

simd_float3 vector(const wire::Vec3& v) { return {v.x(), v.y(), v.z()}; }

float level_metres(const wire::WorldPosition& from, const wire::WorldPosition& to) {
    const auto way = offset_between(from, to);
    return std::hypot(way.x(), way.z());
}

/// And how far that is. Both are in the player's room.
std::pair<Ray, float> look_at(simd_float3 spot, const HeadPose& head) {
    const simd_float3 eyes{head.x, head.y, head.z};
    const auto way = simd_normalize(spot - eyes);
    return {Ray{{eyes.x, eyes.y, eyes.z}, {way.x, way.y, way.z}}, simd_distance(spot, eyes)};
}

}  // namespace

Offer Offer::of(const Pinch& pinch, const OptionsScene& scene, const OptionList& options) {
    auto offer = pinch.ray ? of(*pinch.ray, scene, options, pinch.use) : Offer{};
    offer.pinch = pinch.number;
    return offer;
}

Offer Offer::of(const Ray& look, const OptionsScene& scene, const OptionList& options, PinchUse use) {
    auto target = TargetFinder{scene.ground}.find({look, scene.room}, scene.people, scene.scene,
                                                 scene.things != nullptr ? *scene.things : ThingsMoment{});
    if (meaning_of_hold(use, target, level_metres(scene.here, target.place)) == HoldMeaning::Walk) {
        return {};
    }
    auto offered = options.for_target(target);
    return {.look = look, .metres = target.metres_away,
            .target = std::move(target), .options = std::move(offered)};
}

Offer Offer::of(const HeldPlace& held, const OptionsScene& scene, const OptionList& options) {
    // A little nearer than the map, so that it is in front of it.
    constexpr float kNearer = 0.9F;
    const auto spot = vector(held.map.centre) + vector(held.map.right) * held.spot.right +
                      vector(held.map.up) * held.spot.up;
    const auto [look, metres] = look_at(spot, scene.head);
    Offer offer{.look = look,
                .metres = metres * kNearer,
                .target = {.abilities = {Ability::Map},
                           .place = held.place,
                           .metres_away = level_metres(scene.here, held.place),
                           .is_on_large_map = held.is_on_large_map,
                           .is_marked = held.is_on_mark}};
    offer.options = options.for_target(offer.target);
    return offer;
}

Offer Offer::of(const HeldWaypoint& held, const OptionsScene& scene, const OptionList& options) {
    const auto [look, metres] = look_at(vector(held.spot.centre), scene.head);
    Offer offer{.look = look,
                .metres = metres,
                .target = {.abilities = {Ability::Waypoint},
                           .place = held.waypoint.place,
                           .metres_away = level_metres(scene.here, held.waypoint.place),
                           .name = held.waypoint.name,
                           .is_marked = held.is_goal,
                           .waypoint = held.waypoint.id}};
    offer.options = options.for_target(offer.target);
    return offer;
}

}  // namespace vw::client
