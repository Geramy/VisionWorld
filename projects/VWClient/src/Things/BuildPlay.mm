#include <VWClient/Things/BuildPlay.hpp>

#include <VWClientCore/Ownership/LandWords.hpp>
#include <VWClientCore/Things/ThingOptions.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

namespace vw::client {

BuildPlay::BuildPlay(HandReader& hands, OptionsLink& options, WorldConnection& connection, id<MTLDevice> device)
    : hands_(hands),
      options_(options),
      land_(connection.land_link()),
      desk_(connection.things_link(), [&options](std::string words) { options.on_land_news(std::move(words)); }),
      models_(std::make_unique<ImportedModels>(device, connection.files())),
      skins_(std::make_shared<ImportedSkins>(connection.files())) {
    ThingOptions::add(options.options, desk_,
                      [&options, scripts = connection.scripts_link()](ThingId id) {
                          if (scripts) { scripts->open(id); }
                          options.on_script_page(id);
                      });
}

void BuildPlay::update(const ThingDesk::Scene& scene, const WorldGround& ground, bool is_paused,
                       float seconds) {
    if (is_paused) {
        desk_.let_go();
    }
    auto on_land = scene;
    on_land.ground = [world = scene.scene, &ground](const wire::WorldPosition& place) {
        const auto there = world.from(place);
        const auto here = ground.at(there.x(), there.z());
        const auto height = std::max(here.height, ground.water_at(there.x(), there.z()));
        return here.is_known ? std::optional{height_of(world.at({there.x(), height, there.z()}))}
                             : std::nullopt;
    };
    while (const auto wish = options_.to_build.take()) {
        build(scene.scene, *wish, wish->spot ? wish->spot->place : ahead(scene, ground));
    }
    while (options_.steps_back.take()) {
        desk_.take_back();
    }
    desk_.update(hands_.claims(), on_land, seconds);
    solid_.follow(desk_.moment(), scene.scene);
}

void BuildPlay::build(const Scene& scene, const BuildWish& wish, const wire::WorldPosition& spot) {
    if (const auto city = land_.city_under(spot)) {
        const auto& axes = things::CityFrame{city->place}.axes();
        desk_.place(spot, city->place, wish.form, wish.spot ? scene.yaw_in(axes, wish.spot->yaw) : 0.0F);
    } else {
        // Nobody builds on free ground.
        options_.on_land_news(std::string{in_words(land::Refusal::NotAllowedHere)});
    }
}

wire::WorldPosition BuildPlay::ahead(const ThingDesk::Scene& scene, const WorldGround& ground) {
    const auto& head = scene.head;
    const auto spot = scene.room.to_world({.x = head.x - std::sin(head.yaw) * kAheadMetres,
                                           .z = head.z - std::cos(head.yaw) * kAheadMetres});
    const auto height = std::max(ground.at(spot.x, spot.z).height, ground.water_at(spot.x, spot.z));
    return scene.scene.at({spot.x, height, spot.z});
}

}  // namespace vw::client
