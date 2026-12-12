#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Friends/FriendPresence.hpp>
#include <VWShared/Friends/OwnFriends.hpp>

#include <map>
#include <optional>

namespace vw::server {

/// What one player was told about friends.
struct FriendVisitor {
    PersonId person{};
    /// Something may have changed since the last look.
    bool is_outdated = true;
    std::optional<land::OwnFriends> list{};
    std::map<PersonId, land::FriendPresence> presences{};
};

}  // namespace vw::server
