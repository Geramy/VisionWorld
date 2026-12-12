#pragma once

#include <VWLand/Access/ActionSet.hpp>

#include <cstdint>
#include <string>

namespace vw::land {

enum class RoleId : std::uint32_t {
    /// May do everything, also give away what the group owns. Others cannot remove it.
    Head = 0,
    /// What newcomers get.
    Member = 1,
};

/// What some members of a group may do.
struct Role {
    [[nodiscard]] bool operator==(const Role&) const = default;

    std::string name;
    /// On land that the group owns. Other owners decide about their own.
    ActionSet on_group_land;
    /// May invite and remove members, and give them roles with no more rights than
    /// their own.
    bool manages_members = false;
};

}  // namespace vw::land
