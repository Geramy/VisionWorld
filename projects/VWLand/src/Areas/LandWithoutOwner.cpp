#include <VWLand/Areas/LandRules.hpp>
#include <VWLand/Areas/PublicAccess.hpp>

#include <algorithm>
#include <set>
#include <vector>

namespace vw::land {

Outcome<AreaChanges> LandRules::let_go(const LandOwner& by, AreaId area) const {
    const auto found = owned(by, area);
    if (!found) {
        return found.refusal();
    }
    const auto& left = **found;
    const auto& ground = *map_.ground_at(left.place);
    auto city = *map_.areas().find(left.city);
    const auto heir = left.is_city() ? std::nullopt : city.owner;
    if (heir == by) {
        return Refusal::AlreadyOwner;
    }

    std::vector after{left};
    after.front().owner = heir;
    after.front().is_road = city.is_road;
    const PublicAccess access{ground, after};
    if (!access.reaches_land_of(by) || (heir && !access.reaches_land_of(heir)) ||
        (left.is_road != city.is_road && !access.reaches_everyone())) {
        return Refusal::NoPublicAccess;
    }

    AreaChanges changes;
    const auto is_still_owned = [&](const LandArea* other) {
        return other->id != area && other->owner;
    };
    if (std::ranges::none_of(ground.areas(), is_still_owned)) {
        changes.cities.gone.push_back(city.id);
        for (const auto* every : ground.areas()) {
            changes.areas.gone.push_back(every->id);
        }
        return changes;
    }
    city.owner = heir;
    city.tiles = city.tiles | left.tiles;
    city.offer.reset();
    changes.areas.put.push_back(std::move(city));
    if (!left.is_city()) {
        changes.areas.gone.push_back(area);
    }
    return changes;
}

AreaChanges LandRules::vacate(const std::vector<LandOwner>& gone) const {
    AreaChanges changes;
    std::set<AreaId> cities;
    for (const auto& owner : gone) {
        for (const auto id : map_.owned_by(owner)) {
            changes.areas.put.push_back(*map_.areas().find(id));
            auto& area = changes.areas.put.back();
            area.owner.reset();
            area.offer.reset();
            cities.insert(area.city);
        }
    }
    for (const auto city : cities) {
        const auto& areas = map_.ground_at(map_.cities().find(city)->place)->areas();
        const auto has_other_owner = [&](const LandArea* area) {
            return area->owner && std::ranges::find(gone, *area->owner) == gone.end();
        };
        if (std::ranges::none_of(areas, has_other_owner)) {
            std::erase_if(changes.areas.put, [&](const auto& area) { return area.city == city; });
            changes.cities.gone.push_back(city);
            for (const auto* area : areas) {
                changes.areas.gone.push_back(area->id);
            }
        }
    }
    const auto is_gone = [&](const std::optional<LandOwner>& owner) {
        return owner && std::ranges::find(gone, *owner) != gone.end();
    };
    map_.areas().for_each([&](const LandArea& area) {
        if (area.offer && is_gone(area.offer->buyer) && !is_gone(area.owner)) {
            changes.areas.put.push_back(area);
            changes.areas.put.back().offer.reset();
        }
    });
    return changes;
}

}  // namespace vw::land
