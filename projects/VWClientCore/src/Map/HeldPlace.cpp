#include <VWClientCore/Map/HeldPlace.hpp>

#include <VWClientCore/Map/MapLook.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

/// Where someone looked; beside the map, as eyes do not aim exactly, is its rim.
MapPoint spot_on(const RoundTarget& map, const Ray& look) {
    constexpr float kBeside = 2.0F;
    const auto spot = map.hit(look, kBeside).value_or(RoundTarget::Spot{});
    const auto shrink = 1.0F / std::max(std::hypot(spot.right, spot.up), 1.0F);
    return {spot.right * shrink, spot.up * shrink};
}

bool is_near(const HeldPlace::Mark& mark, const wire::WorldPosition& place, float metres) {
    if (!mark) {
        return false;
    }
    const auto offset = offset_between(*mark, place);
    return std::hypot(offset.x(), offset.z()) <= metres;
}

}  // namespace

HeldPlace HeldPlace::on_small(const RoundTarget& map, const Ray& look, bool is_folded,
                              const wire::WorldPosition& here, float yaw, const Mark& mark) {
    constexpr auto kReach = MapLook::kReachMetres;
    const auto spot = is_folded ? MapPoint{} : spot_on(map, look);
    const auto offset = MapLens{{0, 0}, yaw, kReach}.to_world(spot);
    const auto place = moved_by(here, {offset.x, 0, offset.z});
    return {.place = place,
            .map = map,
            .spot = spot,
            .is_on_mark = !is_folded && is_near(mark, place, kMarkReach * kReach)};
}

HeldPlace HeldPlace::on_large(const RoundTarget& map, const MapPoint& spot, const MapView& view,
                              const Mark& mark) {
    const auto place = view.place_at(spot);
    return {.place = place,
            .map = map,
            .spot = spot,
            .is_on_large_map = true,
            .is_on_mark = is_near(mark, place, kMarkReach * view.reach())};
}

}  // namespace vw::client
