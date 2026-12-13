#include <VWLand/Office/OperatorCommands.hpp>

#include <VWLand/Areas/LandRules.hpp>
#include <VWLand/Office/ModelUse.hpp>
#include <VWLand/People/AdmissionRules.hpp>
#include <VWLand/People/PeopleRules.hpp>
#include <VWLand/Regions/RegionRules.hpp>

#include <algorithm>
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

/// The lists that name a person, without them.
std::vector<AccessList> lists_without(PersonId person, const Commands& base,
                                      const Changes<LandArea>& areas) {
    std::vector<AccessList> all;
    base.books.access.lists().for_each([&](const AccessList& list) {
        auto left = list;
        if (left.grants.erase(person) + left.bans.erase(person) > 0 &&
            std::ranges::find(areas.gone, list.area) == areas.gone.end()) {
            all.push_back(std::move(left));
        }
    });
    return all;
}

/// Those who wear a painted skin that is meant.
std::vector<Person> wearers(const LandBooks& books, const auto& is_meant) {
    std::vector<Person> all;
    books.people.people().for_each([&](const Person& person) {
        const auto skin = person.look ? person.look->painted_skin() : std::nullopt;
        const auto* known = skin ? books.models.find(*skin) : nullptr;
        if (known != nullptr && is_meant(*known)) {
            all.push_back(person);
        }
    });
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

OperatorCommands::Result OperatorCommands::admit(const Arrival& arrival) const {
    const auto known = base_.books.people.person_with(arrival.key);
    const auto person = known ? *known : base_.ids.take<PersonId>();
    return done(AdmissionRules{base_.books.people, base_.now}.admit(arrival, person),
                known ? Deed::Admitted : Deed::AccountAdded, person);
}

OperatorCommands::Result OperatorCommands::replace_key(PersonId person,
                                                       const PersonKey& key) const {
    return done(AdmissionRules{base_.books.people, base_.now}.replace_key(person, key),
                Deed::KeyReplaced, person);
}

OperatorCommands::Result OperatorCommands::enrol(PersonId person) const {
    return done(PeopleRules{base_.books.people}.enrol(person), Deed::AccountAdded, person);
}

OperatorCommands::Result OperatorCommands::suspend(PersonId person,
                                                   const std::optional<Term>& term) const {
    return done(PeopleRules{base_.books.people}.suspend(person, term), Deed::AccountSuspended,
                person);
}

OperatorCommands::Result OperatorCommands::hide_things(PersonId person, bool is_hidden) const {
    auto outcome = PeopleRules{base_.books.people}.hide_things(person, is_hidden);
    if (outcome) {
        // Whoever wears a skin of theirs looks different from now on, too.
        for (auto& wearer : wearers(base_.books, [&](const ImportedModel& skin) { return skin.importer == person; })) {
            if (wearer.id != person) {
                outcome->people.put.push_back(std::move(wearer));
            }
        }
    }
    return done(std::move(outcome), is_hidden ? Deed::ThingsHidden : Deed::ThingsShown, person);
}

OperatorCommands::Result OperatorCommands::take_thing(ThingId id) const {
    if (base_.books.things.things().find(id) == nullptr) {
        return Refusal::NoSuchThing;
    }
    return base_.sent_home(id);
}

OperatorCommands::Result OperatorCommands::take_model(const ImportedModel::Key& file) const {
    const auto* model = base_.books.models.find(file);
    if (model == nullptr) {
        return Refusal::NoSuchThing;
    }
    LandChanges changes;
    changes.models.put.push_back(*model);
    changes.models.put.back().is_taken_away = true;
    base_.books.things.things().for_each([&](const PlacedThing& placed) {
        if (placed.thing.form.model && placed.thing.form.model->file == file) {
            changes.things.gone.push_back(placed.key());
        }
    });
    for (auto& wearer : wearers(base_.books, [&](const ImportedModel& skin) { return skin.key() == file; })) {
        wearer.look->set_painted_skin({});
        changes.people.people.put.push_back(std::move(wearer));
    }
    return base_.logged(std::move(changes), Deed::ModelTakenAway, model->importer);
}

OperatorCommands::Result OperatorCommands::forget_models(
    const std::vector<ImportedModel::Key>& files) const {
    LandChanges changes;
    for (const auto& unused : ModelUse{base_.books}.unused(Time::max())) {
        if (std::ranges::find(files, unused.file) != files.end()) {
            changes.models.gone.push_back(unused.file);
        }
    }
    return changes;
}

OperatorCommands::Result OperatorCommands::remove(PersonId person) const {
    auto outcome = PeopleRules{base_.books.people}.remove(person);
    if (!outcome) {
        return outcome.refusal();
    }
    LandChanges changes;
    changes.people = std::move(*outcome);
    base_.books.models.for_each([&](const ImportedModel& model) {
        if (model.importer == person) {
            changes.models.put.push_back(model);
            changes.models.put.back().importer = {};
        }
    });

    std::vector<LandOwner> gone{person};
    gone.insert(gone.end(), changes.people.groups.gone.begin(), changes.people.groups.gone.end());
    changes.land = LandRules{base_.books.land, base_.ids}.vacate(gone);
    changes.access.gone = changes.land.areas.gone;
    changes.access.put = lists_without(person, base_, changes.land.areas);

    changes.regions = left_regions(base_, changes.land);
    return base_.logged(std::move(changes), Deed::AccountRemoved, person);
}

}  // namespace vw::land
