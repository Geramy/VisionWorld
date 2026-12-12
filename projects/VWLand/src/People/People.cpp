#include <VWLand/People/People.hpp>

namespace vw::land {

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
    friendships_.apply(changes.friendships);
    groups_.apply(changes.groups);
}

}  // namespace vw::land
