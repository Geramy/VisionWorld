#include <VWLand/People/People.hpp>

#include <vector>

namespace vw::land {

std::optional<PersonId> People::person_with(const PersonKey& key) const {
    const auto* found = identities_.find(key);
    return found == nullptr ? std::nullopt : std::optional{found->person};
}

std::vector<DeviceKey> People::devices_of(PersonId person) const {
    const auto found = devices_of_.find(person);
    return found == devices_of_.end() ? std::vector<DeviceKey>{} : found->second;
}

void People::forget(const DeviceKey& device) {
    if (const auto* known = devices_.find(device)) {
        const auto found = devices_of_.find(known->person);
        std::erase(found->second, device);
        if (found->second.empty()) {
            devices_of_.erase(found);
        }
    }
}

bool People::are_friends(PersonId one, PersonId other) const {
    const auto* friendship = friendships_.find(FriendPair::of(one, other));
    return friendship != nullptr && friendship->is_accepted;
}

bool People::exists(const LandOwner& owner) const {
    if (const auto* group = std::get_if<GroupId>(&owner)) {
        return groups_.contains(*group);
    }
    return people_.contains(std::get<PersonId>(owner));
}

bool People::speaks_for(PersonId person, const LandOwner& owner) const {
    if (const auto* id = std::get_if<GroupId>(&owner)) {
        const auto* group = groups_.find(*id);
        return group != nullptr && group->is_head(person);
    }
    return owner == LandOwner{person} && people_.contains(person);
}

void People::apply(const PeopleChanges& changes) {
    people_.apply(changes.people);
    identities_.apply(changes.identities);
    for (const auto& device : changes.devices.gone) {
        forget(device);
    }
    for (const auto& device : changes.devices.put) {
        forget(device.device);
        devices_of_[device.person].push_back(device.device);
    }
    devices_.apply(changes.devices);
    friendships_.apply(changes.friendships);
    groups_.apply(changes.groups);
}

}  // namespace vw::land
