#include <VWLand/Storage/MemoryLandStore.hpp>

#include <VWLand/Core/IdSource.hpp>

namespace vw::land {

std::optional<LandChanges> MemoryLandStore::do_load(std::uint16_t server) const {
    LandChanges all;
    all.land = {.cities = cities_.everything(), .areas = areas_.everything()};
    all.regions = regions_.everything();
    all.people = {.people = people_.everything(),
                  .identities = identities_.everything(),
                  .devices = devices_.everything(),
                  .friendships = friendships_.everything(),
                  .blocks = blocks_.everything(),
                  .groups = groups_.everything()};
    all.access = access_.everything();
    all.things = things_.everything();
    all.models = models_.everything();
    const auto last_id = last_ids_.find(server);
    all.last_id = last_id == last_ids_.end() ? 0 : last_id->second;
    return all;
}

Saving MemoryLandStore::do_save(const LandChanges& changes) {
    cities_.apply(changes.land.cities);
    areas_.apply(changes.land.areas);
    regions_.apply(changes.regions);
    people_.apply(changes.people.people);
    identities_.apply(changes.people.identities);
    devices_.apply(changes.people.devices);
    friendships_.apply(changes.people.friendships);
    blocks_.apply(changes.people.blocks);
    groups_.apply(changes.people.groups);
    access_.apply(changes.access);
    for (const auto id : changes.sent_home) {
        sent_home_.push_back(*things_.find(id));
    }
    things_.apply(changes.things);
    models_.apply(changes.models);
    log_.insert(log_.end(), changes.log.begin(), changes.log.end());
    last_ids_[IdSource::server_of(changes.last_id)] = changes.last_id;
    return Saving::Saved;
}

}  // namespace vw::land
