#include <VWLand/Areas/LandRules.hpp>

#include <VWLand/Areas/PublicAccess.hpp>
#include <VWLand/Core/Name.hpp>

#include <algorithm>
#include <set>
#include <utility>

namespace vw::land {
namespace {

AreaChanges with(LandArea area) {
    AreaChanges changes;
    changes.areas.put.push_back(std::move(area));
    return changes;
}

}  // namespace

Outcome<const LandArea*> LandRules::owned(const LandOwner& by, AreaId area) const {
    const auto* found = map_.areas().find(area);
    if (found == nullptr) {
        return Refusal::NoSuchArea;
    }
    return found->is_owned_by(by) ? Outcome<const LandArea*>{found} : Refusal::NotYours;
}

std::optional<Refusal> LandRules::limit_on(const Claim& claim, const FreeCities& limits) const {
    const auto is_used_up = [](std::size_t count, std::size_t limit) {
        return limit > 0 && count >= limit;
    };
    if (is_used_up(map_.founded_by(claim.by), limits.per_person) ||
        (claim.device && is_used_up(map_.founded_on(*claim.device), limits.per_device))) {
        return Refusal::HasFreeCity;
    }
    return is_used_up(map_.founded_since(claim.now - FreeCities::kWindow), limits.per_hour)
               ? std::optional{Refusal::NoFreeCitiesNow}
               : std::nullopt;
}

Outcome<AreaChanges> LandRules::claim(const Claim& claim, const FreeCities& limits) const {
    const auto* ground = map_.ground_at(claim.place);
    const auto* left_behind =
        ground == nullptr ? nullptr : map_.areas().find(ground->areas().front()->city);
    if (left_behind != nullptr && left_behind->owner) {
        return Refusal::Taken;
    }
    if (const auto refusal = limit_on(claim, limits)) {
        return *refusal;
    }
    if (!is_name(claim.name)) {
        return Refusal::BadName;
    }
    AreaChanges changes;
    const auto id = left_behind == nullptr ? ids_.take<AreaId>() : left_behind->id;
    changes.cities.put.push_back({.id = id,
                                  .place = claim.place,
                                  .name = claim.name,
                                  .founder = claim.by,
                                  .limits = {},
                                  .founded_on = claim.device,
                                  .founded_at = claim.now,
                                  .ground = claim.ground});
    if (left_behind == nullptr) {
        changes.areas.put.push_back({.id = id,
                                     .city = id,
                                     .place = claim.place,
                                     .owner = claim.by,
                                     .tiles = TileSet::whole_city(),
                                     .offer = {}});
        return changes;
    }
    for (const auto* area : ground->areas()) {
        if (!area->owner) {
            changes.areas.put.push_back(*area);
            changes.areas.put.back().owner = claim.by;
        }
    }
    return changes;
}

Outcome<AreaChanges> LandRules::split(const LandOwner& by, AreaId area,
                                      const TileSet& piece) const {
    const auto whole = owned(by, area);
    if (!whole) {
        return whole.refusal();
    }
    auto rest = **whole;
    if (piece.empty() || piece == rest.tiles || !rest.tiles.includes(piece)) {
        return Refusal::BadPiece;
    }
    rest.tiles = rest.tiles - piece;
    rest.offer.reset();
    if (!piece.is_wide_enough() || !rest.tiles.is_wide_enough()) {
        return Refusal::TooNarrow;
    }
    if (!piece.hangs_together() || (!rest.is_city() && !rest.tiles.hangs_together())) {
        return Refusal::InPieces;
    }
    auto parcel = rest;
    parcel.id = ids_.take<AreaId>();
    parcel.tiles = piece;
    auto changes = with(std::move(rest));
    changes.areas.put.push_back(std::move(parcel));
    return changes;
}

Outcome<AreaChanges> LandRules::merge(const LandOwner& by, AreaId area, AreaId other) const {
    const auto first = owned(by, area);
    if (!first) {
        return first.refusal();
    }
    const auto* second = map_.areas().find(other);
    if (second == nullptr || area == other) {
        return Refusal::NoSuchArea;
    }
    if (!second->is_owned_by(by)) {
        return Refusal::DifferentOwners;
    }
    if ((*first)->city != second->city) {
        return Refusal::DifferentCities;
    }
    if ((*first)->is_road != second->is_road) {
        return Refusal::DifferentUse;
    }
    const auto [kept, gone] =
        second->is_city() ? std::pair{second, *first} : std::pair{*first, second};
    auto merged = *kept;
    merged.tiles = kept->tiles | gone->tiles;
    merged.offer.reset();
    if (!merged.is_city() && !merged.tiles.hangs_together()) {
        return Refusal::NotTouching;
    }
    auto changes = with(std::move(merged));
    changes.areas.gone.push_back(gone->id);
    return changes;
}

bool LandRules::can_change_hands(const LandArea& area, const std::optional<LandOwner>& to) const {
    std::vector changed{area};
    changed.front().owner = to;
    const PublicAccess access{*map_.ground_at(area.place), changed};
    return access.reaches_land_of(area.owner) &&
           (to ? access.reaches_land_of(to) : access.reaches(area.tiles));
}

Outcome<AreaChanges> LandRules::transfer(const LandOwner& by, AreaId area,
                                         const LandOwner& to) const {
    const auto given = owned(by, area);
    if (!given) {
        return given.refusal();
    }
    if (by == to) {
        return Refusal::AlreadyOwner;
    }
    if (!can_change_hands(**given, to)) {
        return Refusal::NoPublicAccess;
    }
    auto changed = **given;
    changed.owner = to;
    changed.offer.reset();
    return with(std::move(changed));
}

Outcome<AreaChanges> LandRules::offer(const LandOwner& by, AreaId area,
                                      const std::optional<Offer>& offer) const {
    const auto offered = owned(by, area);
    if (!offered) {
        return offered.refusal();
    }
    if (offer) {
        if (offer->credits <= 0 || offer->credits > Offer::kMaxCredits) {
            return Refusal::BadPrice;
        }
        if (offer->buyer == by) {
            return Refusal::AlreadyOwner;
        }
        if (!can_change_hands(**offered, offer->buyer)) {
            return Refusal::NoPublicAccess;
        }
    }
    auto changed = **offered;
    changed.offer = offer;
    return with(std::move(changed));
}

Outcome<AreaChanges> LandRules::set_road(const LandOwner& by, AreaId area, bool is_road) const {
    const auto found = owned(by, area);
    if (!found) {
        return found.refusal();
    }
    auto changes = with(**found);
    changes.areas.put.front().is_road = is_road;
    if (!is_road &&
        !PublicAccess{*map_.ground_at((*found)->place), changes.areas.put}.reaches_everyone()) {
        return Refusal::NoPublicAccess;
    }
    return changes;
}

Outcome<AreaChanges> LandRules::set_limits(const LandOwner& by, AreaId city,
                                           const CityLimits& limits) const {
    const auto land = owned(by, city);
    if (!land) {
        return land.refusal();
    }
    if (!(*land)->is_city()) {
        return Refusal::WrongKind;
    }
    if (!limits.is_valid()) {
        return Refusal::BadLimits;
    }
    AreaChanges changes;
    changes.cities.put.push_back(*map_.cities().find(city));
    changes.cities.put.back().limits = limits;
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
    return changes;
}

}  // namespace vw::land
