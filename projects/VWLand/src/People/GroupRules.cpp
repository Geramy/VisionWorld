#include <VWLand/People/GroupRules.hpp>

#include <VWLand/Core/Name.hpp>

#include <algorithm>
#include <utility>

namespace vw::land {
namespace {

PeopleChanges with(Group group) {
    PeopleChanges changes;
    changes.groups.put.push_back(std::move(group));
    return changes;
}

PeopleChanges without(GroupId group) {
    PeopleChanges changes;
    changes.groups.gone.push_back(group);
    return changes;
}

void add(Group& group, PersonId person, RoleId role) {
    group.members.emplace(person, Membership{.role = role, .joined = group.next_joined++});
}

bool is_only_head(const Group& group, PersonId person) {
    return group.is_head(person) && std::ranges::count_if(group.members, [](const auto& member) {
                                        return member.second.role == RoleId::Head;
                                    }) == 1;
}

/// Members who run the group are for its heads to deal with.
bool runs(const Group& group, PersonId person) {
    return group.is_head(person) || group.role_of(person)->manages_members;
}

}  // namespace

Outcome<Group> GroupRules::joined_by(PersonId by, GroupId group) const {
    const auto* found = people_.groups().find(group);
    if (found == nullptr) {
        return Refusal::NoSuchGroup;
    }
    return found->members.contains(by) ? Outcome<Group>{*found} : Refusal::NotMember;
}

Outcome<Group> GroupRules::headed_by(PersonId by, GroupId group) const {
    auto found = joined_by(by, group);
    return !found || found->is_head(by) ? found : Refusal::HeadsOnly;
}

Outcome<PeopleChanges> GroupRules::found(PersonId by, const std::string& name) const {
    if (!people_.people().contains(by)) {
        return Refusal::NoSuchPerson;
    }
    if (!is_name(name)) {
        return Refusal::BadName;
    }
    const auto is_headed = [&](GroupId id) { return people_.groups().find(id)->is_head(by); };
    if (std::ranges::count_if(people_.groups_of(by), is_headed) >=
        std::ptrdiff_t{Group::kMaxPerHead}) {
        return Refusal::TooMany;
    }
    Group group;
    group.id = ids_.take<GroupId>();
    group.name = name;
    group.roles.emplace(RoleId::Head, Role{"Head", ActionSet::all(), true});
    group.roles.emplace(RoleId::Member, Role{"Member", {Action::Enter}, false});
    add(group, by, RoleId::Head);
    return with(std::move(group));
}

Outcome<PeopleChanges> GroupRules::invite(PersonId by, GroupId group, PersonId person) const {
    auto changed = joined_by(by, group);
    if (!changed) {
        return changed.refusal();
    }
    if (!changed->role_of(by)->manages_members) {
        return Refusal::NotYours;
    }
    if (!people_.people().contains(person)) {
        return Refusal::NoSuchPerson;
    }
    if (changed->members.contains(person) || !changed->invited.insert(person).second) {
        return Refusal::AlreadyMember;
    }
    if (changed->invited.size() > Group::kMaxInvited) {
        return Refusal::TooMany;
    }
    return with(std::move(*changed));
}

Outcome<PeopleChanges> GroupRules::join(PersonId by, GroupId group) const {
    const auto* found = people_.groups().find(group);
    if (found == nullptr) {
        return Refusal::NoSuchGroup;
    }
    auto changed = *found;
    if (changed.invited.erase(by) == 0) {
        return Refusal::NotInvited;
    }
    add(changed, by, RoleId::Member);
    return with(std::move(changed));
}

Outcome<PeopleChanges> GroupRules::remove(PersonId by, GroupId group, PersonId person) const {
    if (const auto* found = people_.groups().find(group);
        by == person && found != nullptr && found->invited.contains(by)) {
        auto changed = *found;
        changed.invited.erase(by);
        return with(std::move(changed));
    }
    auto changed = joined_by(by, group);
    if (!changed) {
        return changed.refusal();
    }
    if (changed->invited.contains(person) && changed->role_of(by)->manages_members) {
        changed->invited.erase(person);
        return with(std::move(*changed));
    }
    if (!changed->members.contains(person)) {
        return Refusal::NotMember;
    }
    if (by != person) {
        if (!changed->role_of(by)->manages_members) {
            return Refusal::NotYours;
        }
        if (changed->is_head(person) || (runs(*changed, person) && !changed->is_head(by))) {
            return Refusal::HeadsOnly;
        }
    }
    if (changed->members.size() == 1) {
        return without(group);
    }
    if (is_only_head(*changed, person)) {
        return Refusal::LastHead;
    }
    changed->members.erase(person);
    return with(std::move(*changed));
}

Outcome<PeopleChanges> GroupRules::add_role(PersonId by, GroupId group, const Role& role) const {
    auto changed = headed_by(by, group);
    if (!changed) {
        return changed.refusal();
    }
    if (!is_name(role.name)) {
        return Refusal::BadName;
    }
    if (changed->roles.size() >= Group::kMaxRoles) {
        return Refusal::TooMany;
    }
    changed->roles.emplace(RoleId{changed->next_role++}, role);
    return with(std::move(*changed));
}

Outcome<PeopleChanges> GroupRules::change_role(PersonId by, GroupId group, RoleId id,
                                               const Role& role) const {
    auto changed = headed_by(by, group);
    if (!changed) {
        return changed.refusal();
    }
    if (id == RoleId::Head || !changed->roles.contains(id)) {
        return Refusal::NoSuchRole;
    }
    if (!is_name(role.name)) {
        return Refusal::BadName;
    }
    changed->roles.at(id) = role;
    return with(std::move(*changed));
}

Outcome<PeopleChanges> GroupRules::remove_role(PersonId by, GroupId group, RoleId id) const {
    auto changed = headed_by(by, group);
    if (!changed) {
        return changed.refusal();
    }
    if (id == RoleId::Head || id == RoleId::Member || changed->roles.erase(id) == 0) {
        return Refusal::NoSuchRole;
    }
    for (auto& [person, member] : changed->members) {
        member.role = member.role == id ? RoleId::Member : member.role;
    }
    return with(std::move(*changed));
}

Outcome<PeopleChanges> GroupRules::assign(PersonId by, GroupId group, PersonId person,
                                          RoleId role) const {
    auto changed = joined_by(by, group);
    if (!changed) {
        return changed.refusal();
    }
    if (!changed->members.contains(person)) {
        return Refusal::NotMember;
    }
    const auto given = changed->roles.find(role);
    if (given == changed->roles.end()) {
        return Refusal::NoSuchRole;
    }
    if (changed->is_head(by)) {
        if (by != person && changed->is_head(person)) {
            return Refusal::HeadsOnly;
        }
        if (role != RoleId::Head && is_only_head(*changed, person)) {
            return Refusal::LastHead;
        }
    } else {
        const auto& own = *changed->role_of(by);
        if (!own.manages_members) {
            return Refusal::NotYours;
        }
        if (runs(*changed, person) || given->second.manages_members ||
            !own.on_group_land.includes(given->second.on_group_land)) {
            return Refusal::HeadsOnly;
        }
    }
    changed->members.at(person).role = role;
    return with(std::move(*changed));
}

Outcome<PeopleChanges> GroupRules::dissolve(PersonId by, GroupId group) const {
    const auto found = headed_by(by, group);
    return found ? Outcome<PeopleChanges>{without(group)} : found.refusal();
}

}  // namespace vw::land
