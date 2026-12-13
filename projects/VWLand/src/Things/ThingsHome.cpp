#include <VWLand/Things/ThingsHome.hpp>

#include <algorithm>
#include <set>
#include <variant>

namespace vw::land {

void ThingsHome::follow(LandChanges& changes) const {
    const auto& leaving = changes.people.people.gone;
    const auto leaves = [&](const PlacedThing& placed) {
        return std::ranges::find(leaving, placed.thing.owner) != leaving.end();
    };
    if (!leaving.empty()) {
        books_.things.things().for_each([&](const PlacedThing& placed) {
            if (leaves(placed)) {
                changes.things.gone.push_back(placed.key());
            }
        });
    }
    std::set<AreaId> cities;
    const auto note = [&](AreaId id, const std::optional<LandOwner>& owner) {
        const auto* before = books_.land.areas().find(id);
        if (before != nullptr && before->owner != owner) {
            cities.insert(before->city);
        }
    };
    for (const auto& area : changes.land.areas.put) {
        note(area.id, area.owner);
    }
    for (const auto id : changes.land.areas.gone) {
        note(id, std::nullopt);
    }
    for (const auto city : cities) {
        const auto& ground = *books_.land.ground_at(books_.land.cities().find(city)->place);
        for (const auto& [index, cell] : books_.things.cells_of(city)) {
            for (const auto id : cell.things) {
                const auto& placed = *books_.things.things().find(id);
                if (!leaves(placed) &&
                    !stays(placed, *ground.at(placed.tile()), changes.land)) {
                    changes.things.gone.push_back(id);
                    changes.sent_home.push_back(id);
                }
            }
        }
    }
}

bool ThingsHome::stays(const PlacedThing& placed, const LandArea& before,
                       const AreaChanges& land) const {
    const auto tile = placed.tile();
    const auto after = std::ranges::find_if(land.areas.put, [&](const LandArea& area) {
        return area.city == placed.city && area.tiles.contains(tile);
    });
    const auto is_gone = std::ranges::find(land.areas.gone, before.id) != land.areas.gone.end();
    if (after == land.areas.put.end()) {
        return !is_gone;
    }
    const auto owner = placed.thing.owner;
    return after->owner == before.owner ||
           (after->owner && (belongs_to(owner, *after->owner) || !before.owner ||
                             !belongs_to(owner, *before.owner)));
}

bool ThingsHome::belongs_to(PersonId person, const LandOwner& owner) const {
    const auto* group = std::get_if<GroupId>(&owner);
    if (group == nullptr) {
        return owner == LandOwner{person};
    }
    const auto* found = books_.people.groups().find(*group);
    return found != nullptr && found->members.contains(person);
}

}  // namespace vw::land
