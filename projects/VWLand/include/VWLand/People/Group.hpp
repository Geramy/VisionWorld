#pragma once

#include <VWLand/People/Role.hpp>
#include <VWShared/Core/Ids.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <string>

namespace vw::land {

struct Membership {
    [[nodiscard]] bool operator==(const Membership&) const = default;

    RoleId role = RoleId::Member;
    /// Counts up, so a lower number joined earlier.
    std::uint32_t joined = 0;
};

/// People who can own land and get rights together.
struct Group {
    using Key = GroupId;

    static constexpr std::size_t kMaxRoles = 10;
    /// Who have not answered yet.
    static constexpr std::size_t kMaxInvited = 500;
    /// Of one person.
    static constexpr std::size_t kMaxPerHead = 50;

    [[nodiscard]] GroupId key() const { return id; }
    /// Null when the person is not a member.
    [[nodiscard]] const Role* role_of(PersonId person) const {
        const auto member = members.find(person);
        return member == members.end() ? nullptr : &roles.at(member->second.role);
    }
    [[nodiscard]] bool has_in_role(PersonId person, RoleId role) const {
        const auto member = members.find(person);
        return member != members.end() && member->second.role == role;
    }
    [[nodiscard]] bool is_head(PersonId person) const { return has_in_role(person, RoleId::Head); }
    [[nodiscard]] bool operator==(const Group&) const = default;

    GroupId id{};
    std::string name;
    std::map<RoleId, Role> roles;
    std::map<PersonId, Membership> members;
    std::set<PersonId> invited;
    /// Ids of removed roles are not used again, as land may still name them.
    std::uint32_t next_role = static_cast<std::uint32_t>(RoleId::Member) + 1;
    std::uint32_t next_joined = 0;
};

}  // namespace vw::land
