#include <VWLand/People/PeopleRules.hpp>

#include <algorithm>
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
    return with({.id = person, .name = {}, .suspended = {}});
}

Outcome<PeopleChanges> PeopleRules::remove(PersonId person) const {
    if (!people_.people().contains(person)) {
        return Refusal::NoSuchPerson;
    }
    PeopleChanges changes;
    changes.people.gone.push_back(person);
    changes.devices.gone = people_.devices_of(person);
    people_.identities().for_each([&](const Identity& identity) {
        if (identity.person == person) {
            changes.identities.gone.push_back(identity.proof);
        }
    });
    for (const auto other : people_.friends_of(person)) {
        changes.friendships.gone.push_back(FriendPair::of(person, other));
    }
    people_.blocks().for_each([&](const Block& block) {
        if (block.who.by == person || block.who.whom == person) {
            changes.blocks.gone.push_back(block.who);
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
    const auto* known = people_.people().find(person);
    if (known == nullptr) {
        return Refusal::NoSuchPerson;
    }
    auto changed = *known;
    changed.suspended = term;
    return with(changed);
}

Outcome<PeopleChanges> PeopleRules::hide_things(PersonId person, bool is_hidden) const {
    const auto* known = people_.people().find(person);
    if (known == nullptr) {
        return Refusal::NoSuchPerson;
    }
    auto changed = *known;
    changed.has_hidden_things = is_hidden;
    return with(changed);
}

}  // namespace vw::land
