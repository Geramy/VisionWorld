#include <VWLand/People/FriendRules.hpp>

#include <VWLand/Core/Name.hpp>

#include <algorithm>

namespace vw::land {

bool FriendRules::has_room_for_friends(PersonId person) const {
    return std::ranges::count_if(people_.friends_of(person), [&](PersonId other) {
               const auto& one = *people_.friendships().find(FriendPair::of(person, other));
               return one.is_accepted || one.asked_by == person;
           }) < static_cast<std::ptrdiff_t>(Friendship::kMaxPerPerson);
}

bool FriendRules::has_room_for_requests(PersonId person) const {
    return std::ranges::count_if(people_.friends_of(person), [&](PersonId other) {
               const auto& one = *people_.friendships().find(FriendPair::of(person, other));
               return !one.is_accepted && one.asked_by == other;
           }) < static_cast<std::ptrdiff_t>(Friendship::kMaxWaiting);
}

Outcome<PeopleChanges> FriendRules::befriend(PersonId by, PersonId other) const {
    if (by == other || !people_.people().contains(by) || !people_.people().contains(other)) {
        return Refusal::NoSuchPerson;
    }
    if (people_.has_blocked(by, other)) {
        return Refusal::YouBlocked;
    }
    const auto people = FriendPair::of(by, other);
    const auto* known = people_.friendships().find(people);
    if (known != nullptr && (known->is_accepted || known->asked_by == by)) {
        return Refusal::AlreadyMember;
    }
    if (!has_room_for_friends(by) || (known == nullptr && !has_room_for_requests(other))) {
        return Refusal::TooMany;
    }
    PeopleChanges changes;
    changes.friendships.put.push_back({.people = people,
                                       .asked_by = known == nullptr ? by : other,
                                       .is_accepted = known != nullptr});
    return changes;
}

Outcome<PeopleChanges> FriendRules::unfriend(PersonId by, PersonId other) const {
    const auto people = FriendPair::of(by, other);
    if (!people_.friendships().contains(people)) {
        return Refusal::NotMember;
    }
    PeopleChanges changes;
    changes.friendships.gone.push_back(people);
    return changes;
}

Outcome<PeopleChanges> FriendRules::block(PersonId by, PersonId other,
                                          const std::string& known_as) const {
    if (by == other || !people_.people().contains(by) || !people_.people().contains(other)) {
        return Refusal::NoSuchPerson;
    }
    if (people_.has_blocked(by, other)) {
        return Refusal::AlreadyMember;
    }
    if (people_.blocked_by(by).size() >= Block::kMaxPerPerson) {
        return Refusal::TooMany;
    }
    PeopleChanges changes;
    changes.blocks.put.push_back(
        {.who = {.by = by, .whom = other}, .name = is_name(known_as) ? known_as : std::string{}});
    const auto* known = people_.friendships().find(FriendPair::of(by, other));
    if (known != nullptr && (known->is_accepted || known->asked_by == by)) {
        changes.friendships.gone.push_back(known->people);
    }
    return changes;
}

Outcome<PeopleChanges> FriendRules::unblock(PersonId by, PersonId other) const {
    if (!people_.has_blocked(by, other)) {
        return Refusal::NotMember;
    }
    PeopleChanges changes;
    changes.blocks.gone.push_back({.by = by, .whom = other});
    return changes;
}

Outcome<PeopleChanges> FriendRules::open_to(PersonId by, PersonId other,
                                            const std::optional<Openness>& openness) const {
    if (!people_.are_friends(by, other)) {
        return Refusal::NotMember;
    }
    auto changed = *people_.friendships().find(FriendPair::of(by, other));
    changed.open(by, openness);
    PeopleChanges changes;
    changes.friendships.put.push_back(changed);
    return changes;
}

Outcome<PeopleChanges> FriendRules::open_to_all(PersonId by, Openness openness) const {
    const auto* known = people_.people().find(by);
    if (known == nullptr) {
        return Refusal::NoSuchPerson;
    }
    auto changed = *known;
    changed.openness = openness;
    PeopleChanges changes;
    changes.people.put.push_back(changed);
    return changes;
}

}  // namespace vw::land
