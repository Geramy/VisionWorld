#include <VWClient/Options/OptionsDesk.hpp>

#include <VWClientCore/Options/PlaceNameMatch.hpp>
#include <VWClientCore/Options/PlayerDirection.hpp>
#include <VWClientCore/Options/Sightline.hpp>
#include <VWClientCore/Things/ThingWords.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cctype>
#include <format>
#include <numbers>

namespace vw::client {
namespace {

std::string direction(float angle) {
    constexpr std::array words{"north", "northwest", "west", "southwest",
                               "south", "southeast", "east", "northeast"};
    const auto eighth = static_cast<int>(std::lround(angle * 4.0F / std::numbers::pi_v<float>));
    return words[static_cast<std::size_t>((eighth % 8 + 8) % 8)];
}

}  // namespace

void OptionsDesk::describe_for_lemon(const Scene& scene) {
    const auto request = link_.lemon_world_requests.take();
    if (request == nullptr) { return; }
    land_.forget_observation();
    OptionsLink::LemonWorld snapshot{.request = request->request};
    const auto head_ray = Ray::ahead_of(scene.head);
    const Sightline ahead{head_ray, scene.room};
    const auto eye = ahead.at(0);
    const auto yaw = scene.head.yaw + scene.room.yaw();
    const auto here = scene.scene.from(scene.here);
    const auto foot = scene.ground.at(here.x(), here.z());
    const auto facing = direction(scene.scene.yaw_at(scene.here, scene.head.yaw + scene.room.yaw()));
    const auto up = place_of(scene.here).up();
    constexpr auto degrees = 180.0 / std::numbers::pi;
    snapshot.location = std::format("You’re facing {}. The ground here is {}. Your coordinates are {:.3f} latitude and {:.3f} longitude.",
        facing, !foot.is_known ? "unknown" : foot.height < scene.ground.water_at(here.x(), here.z())
            ? "under water" : "dry",
        std::asin(std::clamp(up.y, -1.0, 1.0)) * degrees, std::atan2(up.x, up.z) * degrees);
    const auto& cities = land_.nearby_cities();
    std::vector<std::string_view> matches;
    int best = 2;
    for (const auto& [place, city] : cities) {
        if (city->name.empty()) { continue; }
        if (things::CityFrame{place}.tile_under(scene.here)) {
            snapshot.location += " You’re in " + city->name + ".";
        }
        if (request->place.empty()) { continue; }
        const auto score = place_name_distance(request->place, city->name);
        if (score == 2 || score > best) { continue; }
        if (score < best) {
            matches.clear();
            best = score;
        }
        if (matches.size() < 5) { matches.push_back(city->name); }
    }
    if (!request->place.empty()) {
        if (matches.empty()) { snapshot.places = "I couldn’t find a nearby place with that name."; }
        else if (matches.size() == 1 && best == 0) {
            snapshot.places = std::format("{} is one of the nearby places I know.", matches.front());
        } else if (matches.size() == 1) {
            snapshot.places = std::format("Did you mean {}?", matches.front());
        } else if (std::ranges::all_of(matches, [&](auto name) { return name == matches.front(); })) {
            snapshot.places = "There’s more than one nearby place with that name. Which one do you mean?";
        } else {
            snapshot.places = "I found a few similar names. Which did you mean?";
            for (auto name : matches) { snapshot.places += std::format(" {}.", name); }
        }
    }
    const auto player_count = std::ranges::count_if(scene.people, [&](const AvatarPose& person) {
        return !person.is_blocked && person.companion == CompanionRole::None &&
               std::hypot(person.offset.x() - eye.x(), person.offset.z() - eye.z()) <= 32.0F;
    });
    snapshot.players = player_count == 0 ? "No other players are within 32 metres of you."
        : std::format("There {} {} other {} within 32 metres of you.",
                      player_count == 1 ? "is" : "are", player_count, player_count == 1 ? "player" : "players");

    const auto live_pinch = clicking_pinch();
    const auto ray = live_pinch && live_pinch->ray ? *live_pinch->ray
        : open_ && open_->offer.target.thing != ThingId{} ? open_->offer.look : head_ray;
    const auto offer = Offer::of(ray, scene, link_.options);
    const auto& target = offer.target;
    if (target.thing != ThingId{}) {
        snapshot.selected = std::format("The current pointing ray hits a {} at about {:.0f} metres.",
                                       target.has_material ? target.name : "model", target.metres_away);
        if (target.is_own_thing) { snapshot.selected += " You own it."; }
        else {
            snapshot.selected_owner = target.owner;
            snapshot.owner_name = target.owner_name;
        }
    } else {
        snapshot.selected = "No clear object on the current pointing ray. Ask which object the player means.";
    }
    struct Nearby { float metres; std::string_view shape; wire::Vec3 offset; };
    std::vector<Nearby> nearby;
    constexpr std::size_t kResults = 6;
    nearby.reserve(kResults + 1);
    std::size_t object_count = 0;
    if (scene.things) {
        scene.things->for_each([&](const land::CityPlace& city, const things::Thing& thing) {
            if (thing.id == ThingId{}) { return; }
            const auto position = scene.scene.from(things::CityFrame{city}.world(thing.pose.place));
            const wire::Vec3 offset{position.x() - eye.x(), position.y() - eye.y(), position.z() - eye.z()};
            const auto metres = std::hypot(offset.x(), offset.z());
            if (metres > 32.0F) { return; }
            ++object_count;
            if (nearby.size() == kResults && metres >= nearby.back().metres) { return; }
            nearby.insert(std::ranges::lower_bound(nearby, metres, {}, &Nearby::metres),
                {metres, thing.form.model ? "model" : name_of(thing.form.shape), offset});
            if (nearby.size() > kResults) { nearby.pop_back(); }
        });
    }
    snapshot.surroundings = !foot.is_known ? "The terrain under you is unknown."
        : foot.height < scene.ground.water_at(here.x(), here.z()) ? "There is water over the ground here."
                                                                 : "There is dry land here.";
    if (!scene.things) { snapshot.surroundings += " Nearby object data is unavailable."; }
    else if (nearby.empty()) { snapshot.surroundings += " I don’t know of any objects within 32 metres of you."; }
    else { snapshot.surroundings += std::format(" I know of {} {} within 32 metres of you.",
        object_count, object_count == 1 ? "object" : "objects"); }
    for (const auto& object : nearby) {
        snapshot.surroundings += std::format(" A {} is about {:.0f} metres {} you.", object.shape, object.metres,
                                            direction_from_player(object.offset.x(), object.offset.z(), yaw));
    }
    link_.lemon_world.publish(snapshot);
    if (request->land) {
        land_.observe(target.thing != ThingId{} ? target.place : scene.here,
            [this, snapshot = std::move(snapshot)](LandNews reply) mutable {
                snapshot.land = reply.title_for_lemon(false);
                snapshot.land_without_owner = reply.title_for_lemon(true);
                if (const auto* owner = reply.owner()) {
                    if (const auto* person = std::get_if<PersonId>(&owner->who)) {
                        snapshot.land_owner = *person;
                    }
                }
                link_.lemon_world.publish(std::move(snapshot));
            });
    }
}
}  // namespace vw::client
