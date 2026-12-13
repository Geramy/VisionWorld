#include <VWClient/Things/BuildPlay.hpp>

#include <VWClientCore/Things/ThingOptions.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace vw::client {

BuildPlay::BuildPlay(HandReader& hands, OptionsLink& options, WorldConnection& connection, id<MTLDevice> device)
    : hands_(hands),
      options_(options),
      desk_(connection.things_link(), [&options](std::string words) { options.on_land_news(std::move(words)); }),
      models_(std::make_unique<ImportedModels>(device, connection.files())),
      skins_(std::make_shared<ImportedSkins>(connection.files())) {
    ThingOptions::add(options.options, desk_);
}

void BuildPlay::update(const ThingDesk::Scene& scene, const WorldGround& ground, bool is_paused,
                       float seconds) {
    if (is_paused) {
        desk_.let_go();
    }
    auto on_land = scene;
    on_land.ground = [&scene, &ground](const wire::WorldPosition& place) {
        const auto there = scene.scene.from(place);
        const auto here = ground.at(there.x(), there.z());
        return here.is_known ? std::optional{std::max(here.height, ground.water_at(there.x(), there.z()))}
                             : std::nullopt;
    };
    while (const auto wish = options_.to_build.take()) {
        const auto spot = wish->spot.value_or(BuildWish::Spot{ahead(scene, ground), 0.0F});
        desk_.place(spot.place, wish->form, spot.yaw);
    }
    while (options_.steps_back.take()) {
        desk_.take_back();
    }
    desk_.update(hands_.claims(), on_land, seconds);
    solid_.follow(desk_.moment(), scene.scene);
}

wire::WorldPosition BuildPlay::ahead(const ThingDesk::Scene& scene, const WorldGround& ground) {
    const auto& head = scene.head;
    const auto spot = scene.room.to_world({.x = head.x - std::sin(head.yaw) * kAheadMetres,
                                           .z = head.z - std::cos(head.yaw) * kAheadMetres});
    const auto height = std::max(ground.at(spot.x, spot.z).height, ground.water_at(spot.x, spot.z));
    return scene.scene.at({spot.x, height, spot.z});
}

}  // namespace vw::client
