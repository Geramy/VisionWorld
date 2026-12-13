#include <VWClient/Options/Offer.hpp>

#include <VWClientCore/Options/HoldMeaning.hpp>
#include <VWClientCore/Options/TargetFinder.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <simd/simd.h>

#include <cmath>
#include <utility>

namespace vw::client {

Offer Offer::of(const Pinch& pinch, const OptionsScene& scene, const OptionList& options) {
    Offer offer{.pinch = pinch.number};
    if (!pinch.ray) {
        return offer;
    }
    auto target = TargetFinder{scene.ground}.find({*pinch.ray, scene.room}, scene.people, scene.origin,
                                                 scene.things != nullptr ? *scene.things : ThingsMoment{});
    const auto level = offset_between(scene.here, target.place);
    if (meaning_of_hold(pinch.use, target, std::hypot(level.x(), level.z())) == HoldMeaning::Walk) {
        return offer;
    }
    offer.look = *pinch.ray;
    offer.metres = target.metres_away;
    offer.options = options.for_target(target);
    offer.target = std::move(target);
    return offer;
}

Offer Offer::of(const HeldPlace& held, const OptionsScene& scene, const OptionList& options) {
    // A little nearer than the map, so that it is in front of it.
    constexpr float kNearer = 0.9F;
    const simd_float3 eyes{scene.head.x, scene.head.y, scene.head.z};
    const auto vector = [](const wire::Vec3& v) { return simd_float3{v.x(), v.y(), v.z()}; };
    const auto to_spot = vector(held.map.centre) + vector(held.map.right) * held.spot.right +
                         vector(held.map.up) * held.spot.up - eyes;
    const auto way = simd_normalize(to_spot);
    const auto from_here = offset_between(scene.here, held.place);
    Offer offer{.look = {{eyes.x, eyes.y, eyes.z}, {way.x, way.y, way.z}},
                .metres = simd_length(to_spot) * kNearer,
                .target = {.abilities = {Ability::Map},
                           .place = held.place,
                           .metres_away = std::hypot(from_here.x(), from_here.z()),
                           .is_on_large_map = held.is_on_large_map,
                           .is_marked = held.is_on_mark}};
    offer.options = options.for_target(offer.target);
    return offer;
}

}  // namespace vw::client
