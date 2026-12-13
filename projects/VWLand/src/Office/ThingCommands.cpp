#include <VWLand/Office/ThingCommands.hpp>

namespace vw::land {

ThingCommands::Result ThingCommands::place(const CityPlace& city, const things::ThingForm& form,
                                           const things::ThingPose& pose,
                                           float highest_metres) const {
    const auto* ground = base_.books.land.ground_at(city);
    if (ground == nullptr) {
        return Refusal::NotAllowedHere;
    }
    const auto& where = *base_.books.land.cities().find(ground->areas().front()->city);
    const ThingRules::Wish wish{base_.by, form, pose, highest_metres, base_.now};
    if (const auto refusal = rules_.objection_to(wish, where)) {
        return *refusal;
    }
    LandChanges changes;
    changes.things.put.push_back({.thing = {.id = base_.ids.take<ThingId>(),
                                            .form = form,
                                            .pose = pose,
                                            .owner = base_.by},
                                  .city = where.id,
                                  .place = where.place,
                                  .placed_at = base_.now});
    return changes;
}

ThingCommands::Result ThingCommands::change(ThingId id, const things::ThingForm& form,
                                            const things::ThingPose& pose,
                                            float highest_metres) const {
    const auto* placed = base_.books.things.things().find(id);
    if (placed == nullptr) {
        return Refusal::NoSuchThing;
    }
    const ThingRules::Wish wish{base_.by, form, pose, highest_metres, base_.now};
    if (const auto refusal = rules_.objection_to(wish, *placed)) {
        return *refusal;
    }
    LandChanges changes;
    changes.things.put.push_back(*placed);
    changes.things.put.back().thing.form = form;
    changes.things.put.back().thing.pose = pose;
    return changes;
}

ThingCommands::Result ThingCommands::remove(ThingId id) const {
    const auto* placed = base_.books.things.things().find(id);
    if (placed == nullptr) {
        return Refusal::NoSuchThing;
    }
    if (const auto refusal = rules_.objection_to_removal(base_.by, *placed, base_.now)) {
        return *refusal;
    }
    LandChanges changes;
    changes.things.gone.push_back(id);
    if (placed->thing.owner == base_.by) {
        return changes;
    }
    changes.sent_home.push_back(id);
    return base_.logged(std::move(changes), Deed::ThingSentHome, id);
}

}  // namespace vw::land
