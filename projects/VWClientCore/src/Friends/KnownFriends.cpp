#include <VWClientCore/Friends/KnownFriends.hpp>

#include <algorithm>

namespace vw::client {

void KnownFriends::operator()(const packets::VWFriendsPacket& packet) {
    all_ = packet.all();
    std::erase_if(presences_, [&](const auto& entry) {
        return state_of(entry.first) != land::FriendState::Friends;
    });
    ++changes_;
}

void KnownFriends::operator()(const packets::VWFriendPresencePacket& packet) {
    presences_.insert_or_assign(packet.person(), packet.presence());
    ++changes_;
}

std::optional<land::FriendState> KnownFriends::state_of(PersonId person) const {
    const auto found = std::ranges::find(all_.friends, person, &land::OwnFriend::person);
    return found == all_.friends.end() ? std::nullopt : std::optional{found->state};
}

bool KnownFriends::has_blocked(PersonId person) const {
    return std::ranges::find(all_.blocked, person, &land::BlockedPerson::person) !=
           all_.blocked.end();
}

land::FriendPresence KnownFriends::presence_of(PersonId person) const {
    const auto found = presences_.find(person);
    return found == presences_.end() ? land::FriendPresence{} : found->second;
}

std::size_t KnownFriends::request_count() const {
    return static_cast<std::size_t>(std::ranges::count(all_.friends, land::FriendState::TheyAsked,
                                                       &land::OwnFriend::state));
}

}  // namespace vw::client
