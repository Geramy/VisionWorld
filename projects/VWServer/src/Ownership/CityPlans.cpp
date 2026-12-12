#include <VWServer/Ownership/CityPlans.hpp>

#include <algorithm>
#include <cstdlib>
#include <memory>
#include <string>

namespace vw::server {
namespace {

std::string name_of(const land::LandOwner& owner, const land::People& people) {
    if (const auto* id = std::get_if<GroupId>(&owner)) {
        const auto* group = people.groups().find(*id);
        return group == nullptr ? std::string{} : group->name;
    }
    const auto* person = people.people().find(std::get<PersonId>(owner));
    return person == nullptr ? std::string{} : person->name;
}

/// Where the city with this offset from `centre` is, from 0 to 8, the middle one first.
/// Empty beyond the edge of the world.
std::optional<land::CityPlace> around(const land::CityPlace& centre, std::size_t index) {
    static constexpr std::array<std::array<std::int32_t, 2>, 9> kOffsets{
        {{0, 0}, {-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-1, -1}, {1, -1}, {-1, 1}, {1, 1}}};
    const auto x = std::int64_t{centre.x} + kOffsets[index][0];
    const auto z = std::int64_t{centre.z} + kOffsets[index][1];
    const land::CityPlace place{.x = static_cast<std::int32_t>(x),
                                .z = static_cast<std::int32_t>(z)};
    return place.x == x && place.z == z ? std::optional{place} : std::nullopt;
}

}  // namespace

CityPlans::CityPlans(const land::LandBooks& books) { start_over(books); }

void CityPlans::start_over(const land::LandBooks& books) {
    books.land.cities().for_each(
        [&](const land::City& city) { places_.insert_or_assign(city.id, city.place); });
    for (auto& [place, sheet] : sheets_) {
        sheet.is_old = true;
    }
}

void CityPlans::note(const land::LandChanges& changes, const land::LandBooks& books) {
    for (const auto& city : changes.land.cities.put) {
        places_.insert_or_assign(city.id, city.place);
        renew(city.place);
    }
    for (const auto& area : changes.land.areas.put) {
        renew(area.place);
    }
    for (const auto id : changes.land.cities.gone) {
        if (const auto found = places_.find(id); found != places_.end()) {
            renew(found->second);
            places_.erase(found);
        }
    }
    for (const auto& person : changes.people.people.put) {
        renew_cities_of(person.id, books);
    }
    for (const auto& group : changes.people.groups.put) {
        renew_cities_of(group.id, books);
    }
}

void CityPlans::renew_cities_of(const land::LandOwner& owner, const land::LandBooks& books) {
    for (const auto area : books.land.owned_by(owner)) {
        renew(books.land.areas().find(area)->place);
    }
}

void CityPlans::renew(const land::CityPlace& place) {
    if (const auto found = sheets_.find(place); found != sheets_.end()) {
        found->second.is_old = true;
    }
}

const packets::VWCityPacket* CityPlans::next_for(std::array<Told, 9>& told,
                                                 const land::CityPlace& centre,
                                                 const land::LandBooks& books, TimePoint now) {
    forget_unwanted(now);
    const auto is_near = [&](const Told& known) {
        return known.place && std::abs(std::int64_t{known.place->x} - centre.x) <= 1 &&
               std::abs(std::int64_t{known.place->z} - centre.z) <= 1;
    };
    for (std::size_t i = 0; i < told.size(); ++i) {
        const auto place = around(centre, i);
        if (!place) {
            continue;
        }
        const auto& sheet = sheet_of(*place, books, now);
        auto known = std::ranges::find(told, place, &Told::place);
        if (known != told.end() && known->edition == sheet.edition) {
            continue;
        }
        if (known == told.end()) {
            known = std::ranges::find_if_not(told, is_near);
        }
        *known = {.place = place, .edition = sheet.edition};
        return &sheet.packet;
    }
    return nullptr;
}

const CityPlans::Sheet& CityPlans::sheet_of(const land::CityPlace& place,
                                            const land::LandBooks& books, TimePoint now) {
    auto found = sheets_.find(place);
    if (found == sheets_.end() ||
        (found->second.is_old && now - found->second.made_at >= kTimeBetweenEditions)) {
        found = sheets_
                    .insert_or_assign(
                        place, Sheet{.packet = packets::VWCityPacket{std::make_shared<
                                         const land::CityPlan>(plan_of(place, books))},
                                     .edition = ++last_edition_,
                                     .made_at = now,
                                     .wanted_at = now})
                    .first;
    }
    found->second.wanted_at = now;
    return found->second;
}

void CityPlans::forget_unwanted(TimePoint now) {
    if (now - cleared_at_ < kTimeToKeep) {
        return;
    }
    cleared_at_ = now;
    std::erase_if(sheets_, [&](const auto& entry) {
        return now - entry.second.wanted_at >= kTimeToKeep;
    });
}

land::CityPlan CityPlans::plan_of(const land::CityPlace& place, const land::LandBooks& books) {
    land::CityPlan plan;
    plan.place = place;
    const auto* ground = books.land.ground_at(place);
    if (ground == nullptr) {
        return plan;
    }
    plan.city = ground->areas().front()->city;
    plan.name = books.land.cities().find(plan.city)->name;

    std::map<land::LandOwner, std::uint16_t> owners;
    const auto is_divided = ground->areas().size() > 1;
    plan.tiles.resize(is_divided ? land::Tile::kPerCity : 0);
    for (const auto* area : ground->areas()) {
        std::optional<std::uint16_t> owner;
        if (area->owner) {
            const auto [found, is_new] =
                owners.try_emplace(*area->owner, static_cast<std::uint16_t>(owners.size()));
            if (is_new) {
                plan.owners.push_back(
                    {.who = *area->owner, .name = name_of(*area->owner, books.people)});
            }
            owner = found->second;
        }
        const auto index = static_cast<std::uint16_t>(plan.areas.size());
        plan.areas.push_back({.id = area->id, .owner = owner, .is_road = area->is_road});
        if (is_divided) {
            area->tiles.for_each([&](const land::Tile& tile) { plan.tiles[tile.index()] = index; });
        }
    }
    return plan;
}

}  // namespace vw::server
