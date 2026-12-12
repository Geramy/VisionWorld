#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Land/RoleId.hpp>

#include <string>

namespace vw::land {

/// A group of a player, as they are told about it.
struct OwnGroup {
    [[nodiscard]] bool operator==(const OwnGroup&) const = default;

    GroupId group{};
    std::string name;
    RoleId role = RoleId::Member;
    /// Invited, and not a member yet.
    bool is_invitation = false;
};

}  // namespace vw::land
