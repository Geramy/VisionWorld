#pragma once

#include <VWLand/Core/Shelf.hpp>
#include <VWLand/People/PeopleChanges.hpp>
#include <VWShared/Land/LandOwner.hpp>

#include <optional>
#include <set>
#include <unordered_map>
#include <vector>

namespace vw::land {

/// Everyone with an account, who is friends with whom, and the groups.
class People {
public:
    [[nodiscard]] const Shelf<Person>& people() const { return people_; }
    [[nodiscard]] const Shelf<Identity>& identities() const { return identities_; }
    [[nodiscard]] const Shelf<Device>& devices() const { return devices_; }
    [[nodiscard]] const Shelf<Friendship>& friendships() const { return friendships_; }
    [[nodiscard]] const Shelf<Group>& groups() const { return groups_; }

    /// Empty for someone who was never here.
    [[nodiscard]] std::optional<PersonId> person_with(const PersonKey& key) const;
    [[nodiscard]] std::vector<DeviceKey> devices_of(PersonId person) const;
    /// Those they are in and those they are invited to.
    [[nodiscard]] const std::set<GroupId>& groups_of(PersonId person) const;
    [[nodiscard]] bool are_friends(PersonId one, PersonId other) const;
    [[nodiscard]] bool exists(const LandOwner& owner) const;

    /// True for the owner, and for a head of the group that is the owner.
    [[nodiscard]] bool speaks_for(PersonId person, const LandOwner& owner) const;

    void apply(const PeopleChanges& changes);

private:
    void forget(const DeviceKey& device);
    void forget_people_of(GroupId group);

    Shelf<Person> people_;
    Shelf<Identity> identities_;
    Shelf<Device> devices_;
    std::unordered_map<PersonId, std::vector<DeviceKey>, KeyHash> devices_of_;
    Shelf<Friendship> friendships_;
    Shelf<Group> groups_;
    std::unordered_map<PersonId, std::set<GroupId>, KeyHash> groups_of_;
};

}  // namespace vw::land
