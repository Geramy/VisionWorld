#include <VWServer/Ownership/CityPlans.hpp>

#include <VWServer/Ownership/LandNames.hpp>

#include <algorithm>
#include <memory>
#include <utility>

namespace vw::server {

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

const packets::VWCityPacket* CityPlans::next_for(Told& told, const wire::WorldPosition& place,
                                                 const land::LandBooks& books, TimePoint now) {
    forget_unwanted(now);
    constexpr auto kReach = land::CityPlan::kToldWithinMetres;
    const auto ground = globe::Place::above(place_of(place).up(), 0.0);
    std::erase_if(told, [&](const auto& known) {
        return (known.first.middle - ground).length() > kReach + kMarginMetres;
    });
    const auto is_news = [&](const land::CityPlace& city) {
        const auto& sheet = sheet_of(city, books, now);
        return std::exchange(told[city], sheet.edition) == sheet.edition ? nullptr : &sheet.packet;
    };
    for (const auto* site : books.land.sites().within(place, kReach)) {
        if (const auto* news = is_news(site->place)) {
            return news;
        }
    }
    const auto gone = std::ranges::find_if(told, [&](const auto& known) {
        return books.land.ground_at(known.first) == nullptr;
    });
    if (gone == told.end()) {
        return nullptr;
    }
    const auto& sheet = sheet_of(gone->first, books, now);
    // The sheet may be from before, as it is not renewed too often.
    if (sheet.packet.plan()->is_claimed()) {
        return nullptr;
    }
    told.erase(gone);
    return &sheet.packet;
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
                    {.who = *area->owner, .name = LandNames{books}.of(*area->owner)});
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
