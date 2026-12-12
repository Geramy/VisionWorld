#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Land/RoleId.hpp>

#include <compare>
#include <optional>
#include <variant>

namespace vw::land {

/// The members of a group, or only those in one role.
struct GroupMembers {
    [[nodiscard]] auto operator<=>(const GroupMembers&) const = default;

    GroupId group{};
    std::optional<RoleId> role;
};

/// The friends of the person who owns the land.
struct OwnersFriends {
    [[nodiscard]] auto operator<=>(const OwnersFriends&) const = default;
};

/// Everyone who owns land in a city, or in the cities of a state or country.
struct Neighbours {
    [[nodiscard]] auto operator<=>(const Neighbours&) const = default;

    AreaId region{};
};

struct Everyone {
    [[nodiscard]] auto operator<=>(const Everyone&) const = default;
};

/// Whom a right is given to. The order is the order in which rights are looked at.
using Subject = std::variant<PersonId, GroupMembers, OwnersFriends, Neighbours, Everyone>;

}  // namespace vw::land
