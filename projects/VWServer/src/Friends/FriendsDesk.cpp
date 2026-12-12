#include <VWServer/Friends/FriendsDesk.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <set>
#include <string>
#include <variant>

namespace vw::server {

std::optional<land::Refusal> FriendsDesk::refusal_of(const PlayerSession& asker,
                                                     const land::FriendRequest& deed,
                                                     const SessionTable& sessions,
                                                     const land::LandBooks& books,
                                                     TimePoint now) {
    const auto* ask = std::get_if<land::AskFriend>(&deed);
    if (ask == nullptr || asker.person() == PersonId{}) {
        return std::nullopt;
    }
    const auto is_known = books.people.friendships().contains(
        land::FriendPair::of(asker.person(), ask->person));
    if (is_known) {
        return std::nullopt;
    }
    if (!request_limit_.allows(std::to_string(static_cast<std::uint64_t>(asker.person())), now)) {
        return land::Refusal::TooOften;
    }
    // Nobody is found by trying numbers.
    return can_see(asker, ask->person, sessions) ||
                   FriendBook{books}.are_acquainted(asker.person(), ask->person)
               ? std::nullopt
               : std::optional{land::Refusal::NoSuchPerson};
}

bool FriendsDesk::can_see(const PlayerSession& asker, PersonId other,
                          const SessionTable& sessions) const {
    return std::ranges::any_of(sessions, [&](const auto& entry) {
        return entry.second.person() == other &&
               length(offset_between(asker.avatar().position(),
                                     entry.second.avatar().position())) <= view_distance_;
    });
}

void FriendsDesk::note(const std::optional<land::LandChanges>& changes,
                       const land::LandBooks& books) {
    std::set<PersonId> concerned;
    if (changes) {
        for (const auto& friendship : changes->people.friendships.put) {
            concerned.insert({friendship.people.low, friendship.people.high});
        }
        for (const auto& pair : changes->people.friendships.gone) {
            concerned.insert({pair.low, pair.high});
        }
        for (const auto& block : changes->people.blocks.put) {
            concerned.insert(block.who.by);
        }
        for (const auto& who : changes->people.blocks.gone) {
            concerned.insert(who.by);
        }
        for (const auto& person : changes->people.people.put) {
            concerned.insert(person.id);
            const auto& friends = books.people.friends_of(person.id);
            concerned.insert(friends.begin(), friends.end());
        }
    }
    for (auto& [peer, visitor] : visitors_) {
        visitor.is_outdated |= !changes || concerned.contains(visitor.person);
    }
}

void FriendsDesk::find_everyone(const SessionTable& sessions) {
    here_.clear();
    for (const auto& [peer, session] : sessions) {
        if (session.person() != PersonId{}) {
            here_.emplace(session.person(), &session);
        }
    }
}

void FriendsDesk::forget_strangers(FriendVisitor& visitor, const land::OwnFriends& list) {
    std::set<PersonId> friends;
    for (const auto& one : list.friends) {
        if (one.state == land::FriendState::Friends) {
            friends.insert(one.person);
        }
    }
    std::erase_if(visitor.presences,
                  [&](const auto& entry) { return !friends.contains(entry.first); });
}

}  // namespace vw::server
