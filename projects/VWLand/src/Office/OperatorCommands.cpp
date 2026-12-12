#include <VWLand/Office/OperatorCommands.hpp>

#include <VWLand/Areas/LandRules.hpp>
#include <VWLand/People/PeopleRules.hpp>
#include <VWLand/Regions/RegionRules.hpp>

#include <utility>
#include <vector>

namespace vw::land {
namespace {

/// Takes all cities that lost their owner out of their states.
Changes<Region> left_regions(const Commands& base, const AreaChanges& land) {
    Changes<Region> all;
    auto regions = base.books.regions;
    const RegionRules rules{base.books.land, regions, base.ids};
    const auto leave = [&](AreaId city) {
        const auto changes = rules.remove(city);
        regions.apply(changes);
        all.append(changes);
    };
    for (const auto& area : land.areas.put) {
        if (area.is_city()) {
            leave(area.id);
        }
    }
    for (const auto city : land.cities.gone) {
        leave(city);
    }
    return all;
}

}  // namespace

OperatorCommands::Result OperatorCommands::done(Outcome<PeopleChanges> outcome, Deed deed,
                                                PersonId person) const {
    if (!outcome) {
        return outcome.refusal();
    }
    LandChanges changes;
    changes.people = std::move(*outcome);
    return base_.logged(std::move(changes), deed, person);
}

OperatorCommands::Result OperatorCommands::admit(const DeviceKey& device) const {
    if (base_.books.people.devices().contains(device)) {
        return Refusal::Taken;
    }
    const auto person = base_.ids.take<PersonId>();
    auto result = enrol(person);
    result->people.devices.put.push_back({.device = device, .person = person});
    return result;
}

OperatorCommands::Result OperatorCommands::link(const DeviceKey& device, PersonId person) const {
    return done(PeopleRules{base_.books.people}.link(device, person), Deed::DeviceLinked, person);
}

OperatorCommands::Result OperatorCommands::unlink(const DeviceKey& device) const {
    const auto person = base_.books.people.person_with(device).value_or(PersonId{});
    return done(PeopleRules{base_.books.people}.unlink(device), Deed::DeviceUnlinked, person);
}

OperatorCommands::Result OperatorCommands::enrol(PersonId person) const {
    return done(PeopleRules{base_.books.people}.enrol(person), Deed::AccountAdded, person);
}

OperatorCommands::Result OperatorCommands::suspend(PersonId person,
                                                   const std::optional<Term>& term) const {
    return done(PeopleRules{base_.books.people}.suspend(person, term), Deed::AccountSuspended,
                person);
}

OperatorCommands::Result OperatorCommands::remove(PersonId person) const {
    auto outcome = PeopleRules{base_.books.people}.remove(person);
    if (!outcome) {
        return outcome.refusal();
    }
    LandChanges changes;
    changes.people = std::move(*outcome);

    std::vector<LandOwner> gone{person};
    gone.insert(gone.end(), changes.people.groups.gone.begin(), changes.people.groups.gone.end());
    changes.land = LandRules{base_.books.land, base_.ids}.vacate(gone);
    changes.access.gone = changes.land.areas.gone;

    changes.regions = left_regions(base_, changes.land);
    return base_.logged(std::move(changes), Deed::AccountRemoved, person);
}

}  // namespace vw::land
