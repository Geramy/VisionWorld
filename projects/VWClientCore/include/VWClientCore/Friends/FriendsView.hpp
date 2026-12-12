#pragma once

#include <VWClientCore/Friends/KnownFriends.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Land/OwnGroup.hpp>

#include <map>
#include <optional>
#include <vector>

namespace vw::client {

/// All that the app shows about friends and groups, as it was at one moment.
struct FriendsView {
    KnownFriends friends;
    /// The people around, without guests.
    std::map<PlayerId, PersonId> people{};
    /// Groups that the player is in or invited to.
    std::vector<land::OwnGroup> groups{};
    /// No id for a guest.
    PersonId own{};
    /// Whether the server does not know who the player is, so they can have no friends.
    bool is_guest = false;

    /// Empty for guests and for those out of sight.
    [[nodiscard]] std::optional<PersonId> person_of(PlayerId player) const {
        const auto found = people.find(player);
        return found == people.end() ? std::nullopt : std::optional{found->second};
    }
    /// Empty for someone who is neither a friend nor has asked or been asked.
    [[nodiscard]] std::optional<land::FriendState> state_of(PlayerId player) const {
        const auto person = person_of(player);
        return person ? friends.state_of(*person) : std::nullopt;
    }
    [[nodiscard]] bool has_blocked(PlayerId player) const {
        const auto person = person_of(player);
        return person && friends.has_blocked(*person);
    }
    /// Whether the player may come to a friend however far away they are.
    [[nodiscard]] bool may_go_to(PlayerId player) const {
        const auto person = person_of(player);
        return person && friends.presence_of(*person).player == player;
    }
};

}  // namespace vw::client
