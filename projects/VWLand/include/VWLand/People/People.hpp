#pragma once

#include <VWLand/Core/Shelf.hpp>
#include <VWLand/People/PeopleChanges.hpp>
#include <VWLand/People/PersonLinks.hpp>
#include <VWShared/Land/LandOwner.hpp>

#include <optional>
#include <set>
#include <unordered_map>
#include <vector>

namespace vw::land {

/// Everyone with an account, who is friends with whom or blocked whom, and the groups.
class People {
public:
    [[nodiscard]] const Shelf<Person>& people() const { return people_; }
    [[nodiscard]] const Shelf<Identity>& identities() const { return identities_; }
    [[nodiscard]] const Shelf<Device>& devices() const { return devices_; }
    [[nodiscard]] const Shelf<Friendship>& friendships() const { return friendships_; }
    [[nodiscard]] const Shelf<Block>& blocks() const { return blocks_; }
    [[nodiscard]] const Shelf<Group>& groups() const { return groups_; }

    /// Empty for someone who was never here.
    [[nodiscard]] std::optional<PersonId> person_with(const PersonKey& key) const;
    [[nodiscard]] std::vector<DeviceKey> devices_of(PersonId person) const;
    /// Those they are in and those they are invited to.
    [[nodiscard]] const std::set<GroupId>& groups_of(PersonId person) const;
    [[nodiscard]] bool are_friends(PersonId one, PersonId other) const;
    /// Their friends, those who asked them, and those they asked.
    [[nodiscard]] const std::set<PersonId>& friends_of(PersonId person) const {
        return friends_of_.of(person);
    }
    /// What `person` lets `other` see. Nothing for someone who is not a friend.
    [[nodiscard]] Openness openness_of(PersonId person, PersonId other) const;

    [[nodiscard]] const std::set<PersonId>& blocked_by(PersonId person) const {
        return blocked_by_.of(person);
    }
    [[nodiscard]] bool has_blocked(PersonId by, PersonId other) const {
        return blocks_.contains({.by = by, .whom = other});
    }

    [[nodiscard]] bool exists(const LandOwner& owner) const;

    /// True for the owner, and for a head of the group that is the owner.
    [[nodiscard]] bool speaks_for(PersonId person, const LandOwner& owner) const;

    void apply(const PeopleChanges& changes);

private:
    void forget(const DeviceKey& device);
    void forget_people_of(GroupId group);
    void apply(const Changes<Friendship>& changes);
    void apply(const Changes<Block>& changes);

    Shelf<Person> people_;
    Shelf<Identity> identities_;
    Shelf<Device> devices_;
    std::unordered_map<PersonId, std::vector<DeviceKey>, KeyHash> devices_of_;
    Shelf<Friendship> friendships_;
    PersonLinks friends_of_;
    Shelf<Block> blocks_;
    PersonLinks blocked_by_;
    Shelf<Group> groups_;
    std::unordered_map<PersonId, std::set<GroupId>, KeyHash> groups_of_;
};

}  // namespace vw::land
