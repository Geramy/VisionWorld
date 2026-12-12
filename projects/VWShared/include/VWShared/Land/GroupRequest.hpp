#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Land/RoleId.hpp>

#include <string>
#include <variant>

namespace vw::land {

struct FoundGroup {
    [[nodiscard]] bool operator==(const FoundGroup&) const = default;

    std::string name;
};

struct InvitePerson {
    [[nodiscard]] bool operator==(const InvitePerson&) const = default;

    GroupId group{};
    PersonId person{};
};

/// After an invitation.
struct JoinGroup {
    [[nodiscard]] bool operator==(const JoinGroup&) const = default;

    GroupId group{};
};

/// Also for leaving, and for taking an invitation back.
struct RemoveMember {
    [[nodiscard]] bool operator==(const RemoveMember&) const = default;

    GroupId group{};
    PersonId person{};
};

struct AssignRole {
    [[nodiscard]] bool operator==(const AssignRole&) const = default;

    GroupId group{};
    PersonId person{};
    RoleId role = RoleId::Member;
};

struct DissolveGroup {
    [[nodiscard]] bool operator==(const DissolveGroup&) const = default;

    GroupId group{};
};

/// What someone wants to do with a group.
using GroupRequest = std::variant<FoundGroup, InvitePerson, JoinGroup, RemoveMember, AssignRole,
                                  DissolveGroup>;

}  // namespace vw::land
