#pragma once

#include <VWLand/Areas/LandOwner.hpp>
#include <VWLand/Core/Shelf.hpp>
#include <VWLand/People/PeopleChanges.hpp>

#include <optional>

namespace vw::land {

/// Everyone with an account, who is friends with whom, and the groups.
class People {
public:
    [[nodiscard]] const Shelf<Person>& people() const { return people_; }
    [[nodiscard]] const Shelf<Device>& devices() const { return devices_; }
    [[nodiscard]] const Shelf<Friendship>& friendships() const { return friendships_; }
    [[nodiscard]] const Shelf<Group>& groups() const { return groups_; }

    /// Empty for a device that was never here.
    [[nodiscard]] std::optional<PersonId> person_with(const DeviceKey& device) const;
    [[nodiscard]] bool are_friends(PersonId one, PersonId other) const;
    [[nodiscard]] bool exists(const LandOwner& owner) const;

    /// True for the owner, and for a head of the group that is the owner.
    [[nodiscard]] bool speaks_for(PersonId person, const LandOwner& owner) const;

    void apply(const PeopleChanges& changes);

private:
    Shelf<Person> people_;
    Shelf<Device> devices_;
    Shelf<Friendship> friendships_;
    Shelf<Group> groups_;
};

}  // namespace vw::land
