#pragma once

#include <VWShared/Friends/BlockedPerson.hpp>
#include <VWShared/Friends/Openness.hpp>
#include <VWShared/Friends/OwnFriend.hpp>

#include <vector>

namespace vw::land {

/// All that a player has to do with friends.
struct OwnFriends {
    [[nodiscard]] bool operator==(const OwnFriends&) const = default;

    std::vector<OwnFriend> friends;
    std::vector<BlockedPerson> blocked;
    /// What friends see of the player who have no setting of their own.
    Openness openness = Openness::Nothing;
};

}  // namespace vw::land
