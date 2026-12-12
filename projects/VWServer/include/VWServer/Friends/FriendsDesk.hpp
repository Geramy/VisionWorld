#pragma once

#include <VWLand/Storage/LandChanges.hpp>
#include <VWServer/Friends/FriendBook.hpp>
#include <VWServer/Friends/FriendVisitor.hpp>
#include <VWServer/Presence/ArrivalLimit.hpp>
#include <VWServer/World/SessionTable.hpp>
#include <VWServer/World/WorldRules.hpp>
#include <VWShared/Friends/FriendRequest.hpp>
#include <VWShared/Land/Refusal.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Friends/VWFriendPresencePacket.hpp>
#include <VWShared/Packets/Friends/VWFriendsPacket.hpp>

#include <cstddef>
#include <map>
#include <optional>
#include <unordered_map>

namespace vw::server {

/// Tells players about their friends, and keeps people from finding or pestering others.
/// What becomes of a request is up to the land office, which stores it.
class FriendsDesk {
public:
    explicit FriendsDesk(const WorldRules& rules)
        : view_distance_(rules.view_distance_metres),
          request_limit_(rules.friend_requests_in_a_row, rules.time_per_friend_request) {}

    /// Why someone may not even ask. Whoever is blocked gets the same answers as others.
    [[nodiscard]] std::optional<land::Refusal> refusal_of(const PlayerSession& asker,
                                                          const land::FriendRequest& deed,
                                                          const SessionTable& sessions,
                                                          const land::LandBooks& books,
                                                          TimePoint now);

    /// Something was stored. Empty when nobody knows what changed.
    void note(const std::optional<land::LandChanges>& changes, const land::LandBooks& books);

    void left(PeerId peer) { visitors_.erase(peer); }

    /// One step of the world. It compares how things are with what each was told.
    template <typename Transport>
    void step(net::ITransport<Transport>& transport, const SessionTable& sessions,
              const land::LandBooks& books) {
        ++step_;
        find_everyone(sessions);
        for (const auto& [peer, session] : sessions) {
            if (session.person() != PersonId{} &&
                (session.slot() + step_) % kStepsBetweenTurns == 0 &&
                transport.unsent_bytes(peer) < kMaxWaitingBytes) {
                auto& visitor = visitors_[peer];
                visitor.person = session.person();
                tell(transport, peer, visitor, FriendBook{books});
            }
        }
    }

private:
    /// Each player's turn comes once in this many steps.
    static constexpr std::size_t kStepsBetweenTurns = 15;
    /// Nothing is added while this much waits for a player, as in `PresenceNews`.
    static constexpr std::size_t kMaxWaitingBytes = std::size_t{64} * 1024;

    template <typename Transport>
    void tell(net::ITransport<Transport>& transport, PeerId peer, FriendVisitor& visitor,
              const FriendBook& book) {
        if (visitor.is_outdated) {
            visitor.is_outdated = false;
            auto list = book.list_of(visitor.person);
            if (visitor.list != list) {
                transport.send(peer, packets::VWFriendsPacket{list});
                forget_strangers(visitor, list);
                visitor.list = std::move(list);
            }
        }
        for (const auto& one : visitor.list->friends) {
            if (one.state != land::FriendState::Friends) {
                continue;
            }
            const auto found = here_.find(one.person);
            auto presence = book.presence_for(visitor.person, one.person,
                                              found == here_.end() ? nullptr : found->second);
            auto& told = visitor.presences[one.person];
            if (told != presence) {
                transport.send(peer, packets::VWFriendPresencePacket{one.person, presence});
                told = std::move(presence);
            }
        }
    }

    void find_everyone(const SessionTable& sessions);
    static void forget_strangers(FriendVisitor& visitor, const land::OwnFriends& list);
    [[nodiscard]] bool can_see(const PlayerSession& asker, PersonId other,
                               const SessionTable& sessions) const;

    float view_distance_;
    ArrivalLimit request_limit_;
    std::map<PeerId, FriendVisitor> visitors_;
    /// One session of each person, good for one step.
    std::unordered_map<PersonId, const PlayerSession*, land::KeyHash> here_;
    std::size_t step_ = 0;
};

}  // namespace vw::server
