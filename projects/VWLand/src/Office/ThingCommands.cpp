#include <VWLand/Office/ThingCommands.hpp>

#include <VWLand/Office/ModelUse.hpp>

namespace vw::land {

ThingCommands::Result ThingCommands::place(const CityPlace& city, const things::ThingForm& form,
                                           const things::ThingPose& pose,
                                           float highest_metres) const {
    return place_held(city, form, pose, highest_metres, things::Hold::Fixed);
}

ThingCommands::Result ThingCommands::place_held(const CityPlace& city, const things::ThingForm& form,
                                                const things::ThingPose& pose, float highest_metres,
                                                things::Hold hold, bool interactable,
                                                things::CollisionShape collision) const {
    if (!things::is_valid(hold) || !things::is_valid(collision)) {
        return Refusal::BadThing;
    }
    const auto* ground = base_.books.land.ground_at(city);
    if (ground == nullptr) {
        return Refusal::NotAllowedHere;
    }
    if (form.model) {
        if (const auto refusal = ModelUse{base_.books}.objection_to(*form.model)) {
            return *refusal;
        }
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
                                            .hold = hold,
                                            .interactable = interactable,
                                            .owner = base_.by,
                                            .collision = collision},
                                  .city = where.id,
                                  .place = where.place,
                                  .placed_at = base_.now});
    return changes;
}

ThingCommands::Result ThingCommands::change(ThingId id, const things::ThingForm& form,
                                            const things::ThingPose& pose,
                                            float highest_metres) const {
    const auto* placed = base_.books.things.things().find(id);
    return change_held(id, form, pose, highest_metres,
                       placed != nullptr ? placed->thing.hold : things::Hold::Fixed,
                       placed != nullptr && placed->thing.interactable,
                       placed != nullptr ? placed->thing.collision : things::CollisionShape::Auto);
}

ThingCommands::Result ThingCommands::change_held(ThingId id, const things::ThingForm& form,
                                                 const things::ThingPose& pose, float highest_metres,
                                                 things::Hold hold, bool interactable,
                                                 things::CollisionShape collision) const {
    if (!things::is_valid(hold) || !things::is_valid(collision)) {
        return Refusal::BadThing;
    }
    const auto* placed = base_.books.things.things().find(id);
    if (placed == nullptr) {
        return Refusal::NoSuchThing;
    }
    if (form.model != placed->thing.form.model) {
        return Refusal::BadThing;
    }
    const ThingRules::Wish wish{base_.by, form, pose, highest_metres, base_.now};
    if (const auto refusal = rules_.objection_to(wish, *placed)) {
        return *refusal;
    }
    LandChanges changes;
    changes.things.put.push_back(*placed);
    changes.things.put.back().thing.form = form;
    changes.things.put.back().thing.pose = pose;
    changes.things.put.back().thing.hold = hold;
    changes.things.put.back().thing.interactable = interactable;
    changes.things.put.back().thing.collision = collision;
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
    if (placed->thing.owner != base_.by) {
        return base_.sent_home(id);
    }
    LandChanges changes;
    changes.things.gone.push_back(id);
    return changes;
}

}  // namespace vw::land
