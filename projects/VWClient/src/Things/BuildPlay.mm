#include <VWClient/Things/BuildPlay.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClientCore/Ownership/LandWords.hpp>
#include <VWClientCore/Things/ThingOptions.hpp>
#include <VWClientCore/Things/ThingSight.hpp>
#include <VWClientCore/Things/ThingWords.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <algorithm>
#include <cmath>
#include <format>
#include <numbers>
#include <string>
#include <utility>

namespace vw::client {

BuildPlay::BuildPlay(HandReader& hands, OptionsLink& options, WorldConnection& connection, id<MTLDevice> device)
    : hands_(hands),
      options_(options),
      land_(connection.land_link()),
      scripts_(connection.scripts_link()),
      desk_(connection.things_link(), [&options](std::string words) { options.on_land_news(std::move(words)); }),
      meshes_(std::make_shared<loose::ModelMeshBank>()),
      models_(std::make_unique<ImportedModels>(device, connection.files(), meshes_)),
      skins_(std::make_shared<ImportedSkins>(connection.files())) {
    solid_.set_meshes(meshes_);
    solid_.set_anims(&anims_);
    ThingOptions::add(
        options.options, desk_,
        [&options, scripts = scripts_](ThingId id) {
            if (scripts) { scripts->open(id); }
            options.on_script_page(id);
        },
        [&options, scripts = scripts_](ThingId id) {
            if (options.object_edit) { options.object_edit->select(id); }
            if (scripts) { scripts->open(id); }
            options.on_edit_page(id);
        },
        [scripts = scripts_](ThingId id, std::uint32_t part_id, std::string part_name) {
            if (scripts) { scripts->click_part({id, part_id, std::move(part_name)}); }
        });
}

void BuildPlay::update(const ThingDesk::Scene& scene, const WorldGround& ground, bool is_paused,
                       float seconds, PlayerId me, std::span<const ShownThing> loose) {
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
    clock_sec_ += static_cast<double>(seconds);
    if (scripts_) {
        for (auto& anim : scripts_->take_anims()) {
            anims_.apply(std::move(anim), clock_sec_);
        }
    }
    desk_.update(hands_.claims(), on_land, seconds);
    part_controls_.update(
        hands_.claims(), hands_.places(), scene.room, scene.scene, desk_.moment(), loose,
        meshes_.get(), anims_, is_paused, seconds,
        [scripts = scripts_](things::ThingClick click) {
            if (scripts) { scripts->click_part(std::move(click)); }
        });
    watch_part_click(scene, is_paused || part_controls_.is_holding(), seconds, me, loose);
    update_object_editor();
    solid_.follow(desk_.moment(), scene.scene);
}

void BuildPlay::watch_part_click(const ThingDesk::Scene& scene, bool is_paused, float seconds,
                                 PlayerId me, std::span<const ShownThing> loose) {
    if (is_paused || !scripts_) { pending_click_.reset(); return; }
    const auto free = hands_.claims().unclaimed().clicking();
    const auto& hand = free.other ? free.other : free.walking;
    if (hand) {
        if (!pending_click_ || pending_click_->pinch != hand->number) {
            if (hand->ray) pending_click_ = PendingClick{hand->number, *hand->ray, hand->x, hand->y, hand->z};
            else pending_click_.reset();
        } else {
            pending_click_->held += seconds;
            if (std::hypot(hand->x - pending_click_->x, hand->y - pending_click_->y, hand->z - pending_click_->z) > 0.05F)
                pending_click_->moved = true;
        }
        return;
    }
    if (!pending_click_) return;
    const auto& claimed = hands_.claims().claimed();
    const bool was_claimed = (claimed.other && claimed.other->number == pending_click_->pinch) ||
                             (claimed.walking && claimed.walking->number == pending_click_->pinch);
    const auto click = *pending_click_;
    pending_click_.reset();
    if (was_claimed || click.moved || click.held > 0.30F) return;
    const auto hit = ThingSight::nearest({click.ray, scene.room}, scene.scene, desk_.moment(),
                                         24.0F, loose, meshes_.get());
    if (!hit) return;
    if (!anims_.menu_options(hit->thing.thing.id).empty()) {
        quick_menu_ = make_script_menu(*hit, click.ray, me);
        return;
    }
    StartupLog::write(std::format("Clicked thing {} part '{}' (#{})",
                                  static_cast<std::uint64_t>(hit->thing.thing.id), hit->part_name, hit->part_id));
    scripts_->click_part({hit->thing.thing.id, hit->part_id, hit->part_name});
}

Offer BuildPlay::make_script_menu(const ThingSight::Hit& hit, const Ray& ray, PlayerId me) {
    const auto id = hit.thing.thing.id;
    Offer offer{.look = ray, .metres = hit.metres};
    offer.target.abilities = {Ability::Thing};
    offer.target.thing = id;
    offer.target.part_id = hit.part_id;
    offer.target.part_name = hit.part_name;
    offer.target.name = hit.part_name.empty() ? "Interact" : hit.part_name;
    offer.target.metres_away = hit.metres;
    bool has_stand = false;
    for (const auto& item : anims_.menu_options(id)) {
        if (item.id == "stand") has_stand = true;
        const std::string action = "menu:" + item.id;
        offer.options.push_back({.id = "script-" + item.id, .name = item.label,
                                 .symbol = item.symbol.empty() ? "hand.tap" : item.symbol,
                                 .place = OptionPlace::First,
                                 .act = [scripts = scripts_, id, pid = hit.part_id, pname = hit.part_name, action](const Target&) {
                                     if (scripts) scripts->click_part({id, pid, pname, action});
                                 }});
    }
    if (!has_stand) {
        if (const auto seated = anims_.find_seat_of(me); seated && seated->thing == id) {
            offer.options.push_back({.id = "script-stand", .name = "Stand Up", .symbol = "figure.stand",
                                     .place = OptionPlace::First,
                                     .act = [scripts = scripts_, id](const Target&) {
                                         if (scripts) scripts->click_part({.thing = id, .action = "stand"});
                                     }});
        }
    }
    return offer;
}

void BuildPlay::update_object_editor() {
    auto& edit = options_.object_edit;
    if (!edit) { return; }
    for (const auto& cmd : edit->take_commands()) {
        std::visit([this](const auto& c) {
            using T = std::decay_t<decltype(c)>;
            if constexpr (std::is_same_v<T, ObjectEditLink::SetHold>) { desk_.set_hold(c.thing, c.hold); }
            else if constexpr (std::is_same_v<T, ObjectEditLink::SetInteractable>) { desk_.set_interactable(c.thing, c.interactable); }
            else if constexpr (std::is_same_v<T, ObjectEditLink::SetCollision>) { desk_.set_collision(c.thing, c.collision); }
            else if constexpr (std::is_same_v<T, ObjectEditLink::SetTransform>) {
                const auto half = c.yaw_deg * (std::numbers::pi_v<float> / 360.0F);
                const things::ThingPose pose{.place = things::ThingPlace::at({c.pos_x, c.pos_y, c.pos_z}),
                                             .turn = things::ThingTurn::of({0.0F, std::sin(half), 0.0F, std::cos(half)})};
                desk_.set_pose(c.thing, pose);
                desk_.reform(c.thing, [&](things::ThingForm& form) {
                    const things::ThingSize wanted{.x = static_cast<std::int32_t>(std::lround(c.size_x * 1000.0F)),
                                                   .y = static_cast<std::int32_t>(std::lround(c.size_y * 1000.0F)),
                                                   .z = static_cast<std::int32_t>(std::lround(c.size_z * 1000.0F))};
                    form.size = things::fitted(form, wanted);
                });
            } else if constexpr (std::is_same_v<T, ObjectEditLink::StartGrip>) { desk_.take(c.thing, c.way); }
            else if constexpr (std::is_same_v<T, ObjectEditLink::Remove>) { desk_.remove(c.thing); }
        }, cmd);
    }
    const auto selected = edit->selected();
    if (selected == ThingId{}) { return; }
    ObjectEditLink::View view{};
    view.thing = selected;
    const auto& moment = desk_.moment();
    moment.for_each([&](const land::CityPlace&, const things::Thing& thing) {
        if (thing.id != selected) { return; }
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
        view.yaw_deg = std::atan2(2.0F * (q.w * q.y + q.x * q.z), 1.0F - 2.0F * (q.y * q.y + q.z * q.z)) *
                       (180.0F / std::numbers::pi_v<float>);
        view.hold = thing.hold; view.interactable = thing.interactable; view.collision = thing.collision;
        loose::ModelMeshStats stats{};
        if (thing.form.model) {
            if (const auto entry = meshes_->peek(thing.form.model->file)) {
                stats = entry->stats; view.mesh_bvh_loaded = true;
            } else {
                stats.triangles = thing.form.model->triangles;
                stats.vertices = stats.triangles * 2U;
                stats.complexity = std::max(1U, stats.triangles / 10U);
            }
        } else { stats = loose::ModelMeshBank::stats_for_primitive(thing.form.shape); }
        view.vertices = stats.vertices; view.triangles = stats.triangles;
        view.physics_triangles = stats.physics_triangles; view.materials = stats.materials;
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
