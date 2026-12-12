#include <VWLand/People/PeopleRules.hpp>

#include <algorithm>
#include <cstddef>
#include <utility>

namespace vw::land {
namespace {

PeopleChanges with(const Person& person) {
    PeopleChanges changes;
    changes.people.put.push_back(person);
    return changes;
}

bool has_head(const Group& group) {
    return std::ranges::any_of(group.members, [](const auto& member) {
        return member.second.role == RoleId::Head;
    });
}

}  // namespace

Outcome<PeopleChanges> PeopleRules::enrol(PersonId person) const {
    if (people_.people().contains(person)) {
        return Refusal::AlreadyMember;
    }
    return with({.id = person, .suspended = {}});
}

Outcome<PeopleChanges> PeopleRules::link(const DeviceKey& device, PersonId person) const {
    if (!people_.people().contains(person)) {
        return Refusal::NoSuchPerson;
    }
    if (people_.devices().contains(device)) {
        return Refusal::Taken;
    }
    std::size_t count = 0;
    people_.devices().for_each([&](const Device& known) { count += known.person == person ? 1 : 0; });
    if (count >= Device::kMaxPerPerson) {
        return Refusal::TooMany;
    }
    PeopleChanges changes;
    changes.devices.put.push_back({.device = device, .person = person});
    return changes;
}

Outcome<PeopleChanges> PeopleRules::unlink(const DeviceKey& device) const {
    if (!people_.devices().contains(device)) {
        return Refusal::NoSuchDevice;
    }
    PeopleChanges changes;
    changes.devices.gone.push_back(device);
    return changes;
}

Outcome<PeopleChanges> PeopleRules::remove(PersonId person) const {
    if (!people_.people().contains(person)) {
        return Refusal::NoSuchPerson;
    }
    PeopleChanges changes;
    changes.people.gone.push_back(person);
    people_.devices().for_each([&](const Device& device) {
        if (device.person == person) {
            changes.devices.gone.push_back(device.device);
        }
    });
    people_.friendships().for_each([&](const Friendship& friendship) {
        if (friendship.people.includes(person)) {
            changes.friendships.gone.push_back(friendship.people);
        }
    });
    people_.groups().for_each([&](const Group& group) {
        if (!group.members.contains(person) && !group.invited.contains(person)) {
            return;
        }
        auto rest = group;
        rest.invited.erase(person);
        rest.members.erase(person);
        if (rest.members.empty()) {
            changes.groups.gone.push_back(group.id);
            return;
        }
        if (!has_head(rest)) {
            std::ranges::min_element(rest.members, {}, [](const auto& member) {
                return member.second.joined;
            })->second.role = RoleId::Head;
        }
        changes.groups.put.push_back(std::move(rest));
    });
    return changes;
}

Outcome<PeopleChanges> PeopleRules::suspend(PersonId person, const std::optional<Term>& term) const {
    if (!people_.people().contains(person)) {
        return Refusal::NoSuchPerson;
    }
    return with({.id = person, .suspended = term});
}

Outcome<PeopleChanges> PeopleRules::befriend(PersonId by, PersonId other) const {
    if (by == other || !people_.people().contains(by) || !people_.people().contains(other)) {
        return Refusal::NoSuchPerson;
    }
    const auto people = FriendPair::of(by, other);
    const auto* known = people_.friendships().find(people);
    if (known != nullptr && (known->is_accepted || known->asked_by == by)) {
        return Refusal::AlreadyMember;
    }
    PeopleChanges changes;
    changes.friendships.put.push_back({.people = people,
                                       .asked_by = known == nullptr ? by : other,
                                       .is_accepted = known != nullptr});
    return changes;
}

Outcome<PeopleChanges> PeopleRules::unfriend(PersonId by, PersonId other) const {
    const auto people = FriendPair::of(by, other);
    if (!people_.friendships().contains(people)) {
        return Refusal::NotMember;
    }
    PeopleChanges changes;
    changes.friendships.gone.push_back(people);
    return changes;
}

}  // namespace vw::land
