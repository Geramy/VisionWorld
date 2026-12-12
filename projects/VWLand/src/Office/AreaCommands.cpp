#include <VWLand/Office/AreaCommands.hpp>

#include <VWLand/Regions/RegionRules.hpp>

#include <utility>

namespace vw::land {

LandOwner AreaCommands::party(AreaId area) const {
    const auto* found = base_.books.land.areas().find(area);
    return base_.acting_for(found == nullptr ? std::nullopt : found->owner);
}

AreaCommands::Result AreaCommands::done(Outcome<AreaChanges> outcome, Deed deed, AreaId area) const {
    if (!outcome) {
        return outcome.refusal();
    }
    LandChanges changes;
    changes.land = std::move(*outcome);
    return base_.logged(std::move(changes), deed, area);
}

AreaCommands::Result AreaCommands::done(AccessRules::Result outcome, AreaId area) const {
    if (!outcome) {
        return outcome.refusal();
    }
    LandChanges changes;
    changes.access = std::move(*outcome);
    return base_.logged(std::move(changes), Deed::RightsChanged, area);
}

AreaCommands::Result AreaCommands::claim(const CityPlace& place, const std::string& name) const {
    auto outcome = rules_.claim({.by = base_.by,
                                 .place = place,
                                 .name = name,
                                 .device = base_.device,
                                 .now = base_.now,
                                 .ground = base_.ground},
                                base_.free_cities);
    const auto city = outcome ? outcome->cities.put.front().id : AreaId{};
    auto result = done(std::move(outcome), Deed::Claimed, city);
    if (result) {
        for (const auto& area : result->land.areas.put) {
            result->access.gone.push_back(area.id);
        }
    }
    return result;
}

AreaCommands::Result AreaCommands::split(AreaId area, const TileSet& piece) const {
    auto result = done(rules_.split(party(area), area, piece), Deed::Split, area);
    if (result) {
        auto list = base_.books.access.of(area);
        list.area = result->land.areas.put.back().id;
        result->access.put.push_back(std::move(list));
    }
    return result;
}

AreaCommands::Result AreaCommands::merge(AreaId area, AreaId other) const {
    auto result = done(rules_.merge(party(area), area, other), Deed::Merged, area);
    if (result) {
        const auto kept = result->land.areas.put.front().id;
        const auto gone = result->land.areas.gone.front();
        auto list = base_.books.access.of(kept)
                        .without_ended(base_.now)
                        .narrowed_by(base_.books.access.of(gone).without_ended(base_.now));
        if (list.size() > AccessList::kMaxEntries) {
            return Refusal::TooMany;
        }
        list.area = kept;
        result->access.put.push_back(std::move(list));
        result->access.gone.push_back(gone);
    }
    return result;
}

AreaCommands::Result AreaCommands::transfer(AreaId area, const LandOwner& to) const {
    if (!base_.books.people.exists(to)) {
        return std::holds_alternative<GroupId>(to) ? Refusal::NoSuchGroup : Refusal::NoSuchPerson;
    }
    auto result = done(rules_.transfer(party(area), area, to), Deed::Transferred, area);
    if (result) {
        result->access.gone.push_back(area);
        result->regions =
            RegionRules{base_.books.land, base_.books.regions, base_.ids}.remove(area);
    }
    return result;
}

AreaCommands::Result AreaCommands::offer(AreaId area, const std::optional<Offer>& offer) const {
    if (offer && offer->buyer && !base_.books.people.exists(*offer->buyer)) {
        return Refusal::NoSuchPerson;
    }
    return done(rules_.offer(party(area), area, offer), Deed::Offered, area);
}

AreaCommands::Result AreaCommands::set_road(AreaId area, bool is_road) const {
    return done(rules_.set_road(party(area), area, is_road), Deed::UseChanged, area);
}

AreaCommands::Result AreaCommands::set_limits(AreaId city, const CityLimits& limits) const {
    return done(rules_.set_limits(party(city), city, limits), Deed::LimitsChanged, city);
}

AreaCommands::Result AreaCommands::rename(AreaId city, const std::string& name) const {
    return done(rules_.rename(party(city), city, name), Deed::CityRenamed, city);
}

AreaCommands::Result AreaCommands::let_go(AreaId area) const {
    auto result = done(rules_.let_go(party(area), area), Deed::LetGo, area);
    if (result) {
        result->access.gone = result->land.areas.gone;
        for (const auto& city : result->land.areas.put) {
            if (!city.owner) {
                result->access.gone.push_back(city.id);
            }
        }
        result->regions =
            RegionRules{base_.books.land, base_.books.regions, base_.ids}.remove(area);
    }
    return result;
}

AreaCommands::Result AreaCommands::give(AreaId area, const Subject& to, const Grant& grant) const {
    return done(access_.give(base_.by, area, to, grant, base_.now), area);
}

AreaCommands::Result AreaCommands::ban(AreaId area, PersonId person, const Term& term) const {
    return done(access_.ban(base_.by, area, person, term, base_.now), area);
}

AreaCommands::Result AreaCommands::unban(AreaId area, PersonId person) const {
    return done(access_.unban(base_.by, area, person, base_.now), area);
}

}  // namespace vw::land
