#pragma once

#include <VWLand/Core/IdSource.hpp>
#include <VWLand/Core/Outcome.hpp>
#include <VWLand/People/People.hpp>

#include <string>

namespace vw::land {

/// How groups are run. Nobody can give a right they do not hold, or raise themselves.
class GroupRules {
public:
    GroupRules(const People& people, IdSource& ids) : people_(people), ids_(ids) {}

    /// `by` becomes the first head.
    [[nodiscard]] Outcome<PeopleChanges> found(PersonId by, const std::string& name) const;

    [[nodiscard]] Outcome<PeopleChanges> invite(PersonId by, GroupId group, PersonId person) const;
    [[nodiscard]] Outcome<PeopleChanges> join(PersonId by, GroupId group) const;

    /// Leaves the group, turns down an invitation, or sends someone else away. The last head cannot go while
    /// there are other members.
    [[nodiscard]] Outcome<PeopleChanges> remove(PersonId by, GroupId group, PersonId person) const;

    /// Adds a role, whose id the group then has as the one before `next_role`.
    [[nodiscard]] Outcome<PeopleChanges> add_role(PersonId by, GroupId group,
                                                  const Role& role) const;
    [[nodiscard]] Outcome<PeopleChanges> change_role(PersonId by, GroupId group, RoleId id,
                                                     const Role& role) const;
    /// Its members become plain members.
    [[nodiscard]] Outcome<PeopleChanges> remove_role(PersonId by, GroupId group, RoleId id) const;

    [[nodiscard]] Outcome<PeopleChanges> assign(PersonId by, GroupId group, PersonId person,
                                                RoleId role) const;

    [[nodiscard]] Outcome<PeopleChanges> dissolve(PersonId by, GroupId group) const;

private:
    /// A copy to change, for someone who is in the group.
    [[nodiscard]] Outcome<Group> joined_by(PersonId by, GroupId group) const;
    [[nodiscard]] Outcome<Group> headed_by(PersonId by, GroupId group) const;

    const People& people_;
    IdSource& ids_;
};

}  // namespace vw::land
