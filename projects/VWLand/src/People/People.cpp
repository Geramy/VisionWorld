#include <VWLand/People/People.hpp>

#include <algorithm>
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

const std::set<GroupId>& People::groups_of(PersonId person) const {
    static const std::set<GroupId> kNone;
    const auto found = groups_of_.find(person);
    return found == groups_of_.end() ? kNone : found->second;
}

void People::forget_people_of(GroupId id) {
    const auto* group = groups_.find(id);
    if (group == nullptr) {
        return;
    }
    const auto forget_one = [&](PersonId person) {
        const auto found = groups_of_.find(person);
        if (found != groups_of_.end() && found->second.erase(id) > 0 && found->second.empty()) {
            groups_of_.erase(found);
        }
    };
    for (const auto& [person, membership] : group->members) {
        forget_one(person);
    }
    std::ranges::for_each(group->invited, forget_one);
}

bool People::are_friends(PersonId one, PersonId other) const {
    const auto* friendship = friendships_.find(FriendPair::of(one, other));
    return friendship != nullptr && friendship->is_accepted;
}

Openness People::openness_of(PersonId person, PersonId other) const {
    const auto* friendship = friendships_.find(FriendPair::of(person, other));
    const auto* known = people_.find(person);
    return friendship == nullptr || !friendship->is_accepted || known == nullptr
               ? Openness::Nothing
               : friendship->openness_of(person).value_or(known->openness);
}

void People::apply(const Changes<Friendship>& changes) {
    for (const auto& pair : changes.gone) {
        friends_of_.remove(pair.low, pair.high);
        friends_of_.remove(pair.high, pair.low);
    }
    for (const auto& friendship : changes.put) {
        friends_of_.add(friendship.people.low, friendship.people.high);
        friends_of_.add(friendship.people.high, friendship.people.low);
    }
    friendships_.apply(changes);
}

void People::apply(const Changes<Block>& changes) {
    for (const auto& who : changes.gone) {
        blocked_by_.remove(who.by, who.whom);
    }
    for (const auto& block : changes.put) {
        blocked_by_.add(block.who.by, block.who.whom);
    }
    blocks_.apply(changes);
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
    apply(changes.friendships);
    apply(changes.blocks);
    for (const auto id : changes.groups.gone) {
        forget_people_of(id);
    }
    for (const auto& group : changes.groups.put) {
        forget_people_of(group.id);
        for (const auto& [person, membership] : group.members) {
            groups_of_[person].insert(group.id);
        }
        for (const auto person : group.invited) {
            groups_of_[person].insert(group.id);
        }
    }
    groups_.apply(changes.groups);
}

}  // namespace vw::land
