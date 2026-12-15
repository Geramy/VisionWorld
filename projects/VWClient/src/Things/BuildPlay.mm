#include <VWClient/Things/BuildPlay.hpp>

#include <VWClientCore/Ownership/LandWords.hpp>
#include <VWClientCore/Things/ThingOptions.hpp>
#include <VWClientCore/Things/ThingWords.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>
#include <utility>

namespace vw::client {

BuildPlay::BuildPlay(HandReader& hands, OptionsLink& options, WorldConnection& connection, id<MTLDevice> device)
    : hands_(hands),
      options_(options),
      land_(connection.land_link()),
      desk_(connection.things_link(), [&options](std::string words) { options.on_land_news(std::move(words)); }),
      meshes_(std::make_shared<loose::ModelMeshBank>()),
      models_(std::make_unique<ImportedModels>(device, connection.files(), meshes_)),
      skins_(std::make_shared<ImportedSkins>(connection.files())) {
    solid_.set_meshes(meshes_);
    ThingOptions::add(
        options.options, desk_,
        [&options, scripts = connection.scripts_link()](ThingId id) {
            if (scripts) { scripts->open(id); }
            options.on_script_page(id);
        },
        [&options, scripts = connection.scripts_link()](ThingId id) {
            if (options.object_edit) { options.object_edit->select(id); }
            if (scripts) { scripts->open(id); }
            options.on_edit_page(id);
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
    update_object_editor();
    solid_.follow(desk_.moment(), scene.scene);
}

void BuildPlay::update_object_editor() {
    auto& edit = options_.object_edit;
    if (!edit) {
        return;
    }
    for (const auto& cmd : edit->take_commands()) {
        std::visit(
            [this](const auto& c) {
                using T = std::decay_t<decltype(c)>;
                if constexpr (std::is_same_v<T, ObjectEditLink::SetHold>) {
                    desk_.set_hold(c.thing, c.hold);
                } else if constexpr (std::is_same_v<T, ObjectEditLink::SetInteractable>) {
                    desk_.set_interactable(c.thing, c.interactable);
                } else if constexpr (std::is_same_v<T, ObjectEditLink::SetCollision>) {
                    desk_.set_collision(c.thing, c.collision);
                } else if constexpr (std::is_same_v<T, ObjectEditLink::SetTransform>) {
                    const auto rad = c.yaw_deg * (std::numbers::pi_v<float> / 180.0F);
                    const auto half = rad * 0.5F;
                    const things::ThingPose pose{
                        .place = things::ThingPlace::at({c.pos_x, c.pos_y, c.pos_z}),
                        .turn = things::ThingTurn::of({0.0F, std::sin(half), 0.0F, std::cos(half)})};
                    desk_.set_pose(c.thing, pose);
                    desk_.reform(c.thing, [&](things::ThingForm& form) {
                        const things::ThingSize wanted{
                            .x = static_cast<std::int32_t>(std::lround(c.size_x * 1000.0F)),
                            .y = static_cast<std::int32_t>(std::lround(c.size_y * 1000.0F)),
                            .z = static_cast<std::int32_t>(std::lround(c.size_z * 1000.0F))};
                        form.size = things::fitted(form, wanted);
                    });
                } else if constexpr (std::is_same_v<T, ObjectEditLink::StartGrip>) {
                    desk_.take(c.thing, c.way);
                } else if constexpr (std::is_same_v<T, ObjectEditLink::Remove>) {
                    desk_.remove(c.thing);
                }
            },
            cmd);
    }
    const auto selected = edit->selected();
    if (selected == ThingId{}) {
        return;
    }
    ObjectEditLink::View view{};
    view.thing = selected;
    const auto& moment = desk_.moment();
    moment.for_each([&](const land::CityPlace&, const things::Thing& thing) {
        if (thing.id != selected) {
            return;
        }
        view.exists = true;
        view.is_own = moment.is_own(thing);
        view.has_model = thing.form.model.has_value();
        view.name = thing.form.model ? "Imported 3D Object" : std::string{name_of(thing.form.shape)};
        view.owner_name = moment.owner_name(thing);
        const auto pos = thing.pose.place.metres();
        const auto sz = thing.form.size.metres();
        view.pos_x = pos.x; view.pos_y = pos.y; view.pos_z = pos.z;
        view.size_x = sz.x; view.size_y = sz.y; view.size_z = sz.z;
        const auto q = thing.pose.turn.rotation();
        const float siny = 2.0F * (q.w * q.y + q.x * q.z);
        const float cosy = 1.0F - 2.0F * (q.y * q.y + q.z * q.z);
        view.yaw_deg = std::atan2(siny, cosy) * (180.0F / std::numbers::pi_v<float>);
        view.hold = thing.hold;
        view.interactable = thing.interactable;
        view.collision = thing.collision;
        loose::ModelMeshStats stats{};
        if (thing.form.model) {
            if (const auto entry = meshes_->peek(thing.form.model->file)) {
                stats = entry->stats;
                view.mesh_bvh_loaded = true;
            } else {
                stats.triangles = thing.form.model->triangles;
                stats.vertices = stats.triangles * 2U;
                stats.complexity = std::max(1U, stats.triangles / 10U);
            }
        } else {
            stats = loose::ModelMeshBank::stats_for_primitive(thing.form.shape);
        }
        view.vertices = stats.vertices;
        view.triangles = stats.triangles;
        view.physics_triangles = stats.physics_triangles;
        view.materials = stats.materials;
        view.complexity = stats.complexity;
    });
    const auto prev = edit->view();
    if (prev->thing != view.thing || prev->exists != view.exists || prev->hold != view.hold ||
        prev->interactable != view.interactable || prev->collision != view.collision ||
        prev->mesh_bvh_loaded != view.mesh_bvh_loaded || prev->vertices != view.vertices ||
        prev->complexity != view.complexity || std::fabs(prev->pos_x - view.pos_x) > 0.005F ||
        std::fabs(prev->pos_y - view.pos_y) > 0.005F || std::fabs(prev->pos_z - view.pos_z) > 0.005F ||
        std::fabs(prev->size_x - view.size_x) > 0.005F || std::fabs(prev->yaw_deg - view.yaw_deg) > 0.2F) {
        edit->publish(std::move(view));
    }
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
