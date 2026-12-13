#include <VWClient/Things/BuildPlay.hpp>

#include <VWClientCore/Things/ThingOptions.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace vw::client {

BuildPlay::BuildPlay(HandReader& hands, OptionsLink& options, ThingsLink& things)
    : hands_(hands),
      options_(options),
      desk_(things, [&options](std::string words) { options.on_land_news(std::move(words)); }) {
    ThingOptions::add(options.options, desk_);
}

void BuildPlay::update(const ThingDesk::Scene& scene, const WorldGround& ground, bool is_paused,
                       float seconds) {
    if (is_paused) {
        desk_.let_go();
    }
    auto on_land = scene;
    on_land.ground = [origin = scene.origin, &ground](const wire::WorldPosition& place) {
        const auto there = offset_between(origin, place);
        const auto here = ground.at(there.x(), there.z());
        return here.is_known ? std::optional{std::max(here.height, ground.water_at(there.x(), there.z()))}
                             : std::nullopt;
    };
    while (const auto shape = options_.shapes_to_build.take()) {
        desk_.place(ahead(scene, ground), *shape);
    }
    while (options_.steps_back.take()) {
        desk_.take_back();
    }
    desk_.update(hands_.claims(), on_land, seconds);
    solid_.follow(desk_.moment(), scene.origin);
}

wire::WorldPosition BuildPlay::ahead(const ThingDesk::Scene& scene, const WorldGround& ground) {
    const auto& head = scene.head;
    const auto spot = scene.room.to_world({.x = head.x - std::sin(head.yaw) * kAheadMetres,
                                           .z = head.z - std::cos(head.yaw) * kAheadMetres});
    const auto height = std::max(ground.at(spot.x, spot.z).height, ground.water_at(spot.x, spot.z));
    return moved_by(scene.origin, {spot.x, height, spot.z});
}

}  // namespace vw::client
