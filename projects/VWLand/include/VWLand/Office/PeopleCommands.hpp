#pragma once

#include <VWLand/Office/Commands.hpp>
#include <VWLand/People/GroupRules.hpp>
#include <VWLand/People/PeopleRules.hpp>

#include <string>

namespace vw::land {

/// What people do about their friends and groups.
class PeopleCommands {
public:
    using Result = Commands::Result;

    explicit PeopleCommands(const Commands& base)
        : base_(base), people_(base.books.people), groups_(base.books.people, base.ids) {}

    [[nodiscard]] Result befriend(PersonId other) const;
    [[nodiscard]] Result unfriend(PersonId other) const;

    [[nodiscard]] Result found_group(const std::string& name) const;
    [[nodiscard]] Result invite(GroupId group, PersonId person) const;
    [[nodiscard]] Result join(GroupId group) const;
    /// A group cannot end while it owns land.
    [[nodiscard]] Result remove(GroupId group, PersonId person) const;
    [[nodiscard]] Result dissolve(GroupId group) const;

    [[nodiscard]] Result add_role(GroupId group, const Role& role) const;
    [[nodiscard]] Result change_role(GroupId group, RoleId id, const Role& role) const;
    [[nodiscard]] Result remove_role(GroupId group, RoleId id) const;
    [[nodiscard]] Result assign(GroupId group, PersonId person, RoleId role) const;

private:
    [[nodiscard]] Result done(Outcome<PeopleChanges> outcome) const;

    Commands base_;
    PeopleRules people_;
    GroupRules groups_;
};

}  // namespace vw::land
