#pragma once

#include <VWLand/Access/AccessBook.hpp>
#include <VWLand/Areas/LandMap.hpp>
#include <VWLand/People/People.hpp>
#include <VWLand/Regions/RegionMap.hpp>
#include <VWLand/Storage/LandChanges.hpp>
#include <VWLand/Things/ThingBook.hpp>

namespace vw::land {

/// All that is known about land, the things on it and people, as it is now.
struct LandBooks {
    void apply(const LandChanges& changes) {
        people.apply(changes.people);
        land.apply(changes.land);
        regions.apply(changes.regions);
        access.apply(changes.access);
        things.apply(changes.things);
        models.apply(changes.models);
    }

    /// What would take `changes` back after `apply`. The log stays empty.
    [[nodiscard]] LandChanges undo_of(const LandChanges& changes) const {
        LandChanges undo;
        undo.land = {.cities = land.cities().undo_of(changes.land.cities),
                     .areas = land.areas().undo_of(changes.land.areas)};
        undo.regions = regions.regions().undo_of(changes.regions);
        undo.people = {.people = people.people().undo_of(changes.people.people),
                       .identities = people.identities().undo_of(changes.people.identities),
                       .devices = people.devices().undo_of(changes.people.devices),
                       .friendships = people.friendships().undo_of(changes.people.friendships),
                       .blocks = people.blocks().undo_of(changes.people.blocks),
                       .groups = people.groups().undo_of(changes.people.groups)};
        undo.access = access.lists().undo_of(changes.access);
        undo.things = things.things().undo_of(changes.things);
        undo.models = models.undo_of(changes.models);
        return undo;
    }

    /// False for what nobody may meet, as the things of its owner are hidden.
    [[nodiscard]] bool shows(const PlacedThing& placed) const {
        const auto* owner = people.people().find(placed.thing.owner);
        return owner == nullptr || !owner->has_hidden_things;
    }

    LandMap land;
    RegionMap regions;
    People people;
    AccessBook access;
    ThingBook things;
    Shelf<ImportedModel> models;
};

}  // namespace vw::land
