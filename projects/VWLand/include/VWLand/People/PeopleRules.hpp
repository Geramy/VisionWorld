#pragma once

#include <VWLand/Core/Outcome.hpp>
#include <VWLand/People/People.hpp>

#include <optional>

namespace vw::land {

/// How accounts come and go, and how people become friends.
class PeopleRules {
public:
    explicit PeopleRules(const People& people) : people_(people) {}

    [[nodiscard]] Outcome<PeopleChanges> enrol(PersonId person) const;

    /// Makes a device one of theirs. It must not be anyone's yet.
    [[nodiscard]] Outcome<PeopleChanges> link(const DeviceKey& device, PersonId person) const;
    [[nodiscard]] Outcome<PeopleChanges> unlink(const DeviceKey& device) const;

    /// Takes someone out of all friendships and groups as well. The longest-standing
    /// member follows the last head of a group, and an empty group is gone.
    [[nodiscard]] Outcome<PeopleChanges> remove(PersonId person) const;

    /// `nullopt` ends a suspension.
    [[nodiscard]] Outcome<PeopleChanges> suspend(PersonId person,
                                                 const std::optional<Term>& term) const;

    /// Asks for a friendship, or agrees to one that the other asked for.
    [[nodiscard]] Outcome<PeopleChanges> befriend(PersonId by, PersonId other) const;

    /// Ends a friendship, or turns down or takes back a request.
    [[nodiscard]] Outcome<PeopleChanges> unfriend(PersonId by, PersonId other) const;

private:
    const People& people_;
};

}  // namespace vw::land
