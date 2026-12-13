#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Friends/FriendPresence.hpp>
#include <VWShared/Friends/OwnFriends.hpp>
#include <VWShared/Packets/Friends/VWFriendPresencePacket.hpp>
#include <VWShared/Packets/Friends/VWFriendsPacket.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>

namespace vw::client {

/// What the server has told this player about their friends.
class KnownFriends {
public:
    void operator()(const packets::VWFriendsPacket& packet);
    void operator()(const packets::VWFriendPresencePacket& packet);

    /// Friends, requests and those the player blocked.
    [[nodiscard]] const land::OwnFriends& all() const { return all_; }
    /// Grows with every change.
    [[nodiscard]] std::uint64_t change_count() const { return changes_; }

    /// Empty for someone who is neither a friend nor has asked or been asked.
    [[nodiscard]] std::optional<land::FriendState> state_of(PersonId person) const;
    [[nodiscard]] bool has_blocked(PersonId person) const;
    /// A slip of the hand must not end a friendship, so friends are blocked on the page, which
    /// asks first.
    [[nodiscard]] bool can_be_blocked(PersonId person) const {
        return !has_blocked(person) && state_of(person) != land::FriendState::Friends;
    }
    /// As for someone who is away until the server says more.
    [[nodiscard]] land::FriendPresence presence_of(PersonId person) const;

    /// How many people wait for an answer.
    [[nodiscard]] std::size_t request_count() const;

private:
    land::OwnFriends all_;
    std::map<PersonId, land::FriendPresence> presences_;
    std::uint64_t changes_ = 0;
};

}  // namespace vw::client
