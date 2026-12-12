#pragma once

#include <VWServer/Chat/ChatDesk.hpp>
#include <VWServer/Friends/FriendsDesk.hpp>
#include <VWServer/Ownership/OwnershipDesk.hpp>
#include <VWServer/Travel/TravelPermits.hpp>
#include <VWServer/World/SessionTable.hpp>
#include <VWServer/World/WorldRules.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Friends/VWFriendRequestPacket.hpp>
#include <VWShared/Packets/Land/VWLandAnswerPacket.hpp>

#include <optional>

namespace vw::server {

/// What players ask of the people who run the world and of one another. The ownership desk
/// keeps it all in order, as it knows who everyone is.
template <typename Store>
class CommunityDesk {
public:
    /// `ownership` must outlive this.
    CommunityDesk(OwnershipDesk<Store>& ownership, const WorldRules& rules)
        : ownership_(ownership), friends_(rules), chat_(rules.chat) {}

    void left(PeerId peer) { friends_.left(peer); }

    /// Takes what a player in the world asks for.
    template <typename Transport, typename Packet>
    void hear(net::ITransport<Transport>& transport, const PlayerSession& from,
              const Packet& packet, const SessionTable& sessions, TimePoint now) {
        if (const auto refusal = refusal_of(from, packet, sessions, now)) {
            transport.send(from.peer(),
                           packets::VWLandAnswerPacket::refused(packet.request(), *refusal));
        } else if (const auto answer = ownership_.ask(from.peer(), packet, now)) {
            transport.send(from.peer(), *answer);
        }
    }

    /// Takes what a player in the world writes to others.
    template <typename Transport>
    void hear(net::ITransport<Transport>& transport, const PlayerSession& from,
              const packets::VWChatSendPacket& packet, const SessionTable& sessions,
              TimePoint now) {
        transport.send(from.peer(),
                       chat_.hear(from, packet, sessions, ownership_.books().people, now));
    }

    /// One step of the world, after that of the ownership desk, which returned `orders`.
    template <typename Transport>
    void step(net::ITransport<Transport>& transport, const SessionTable& sessions,
              const typename OwnershipDesk<Store>::Orders& orders) {
        for (const auto& changes : orders.stored) {
            friends_.note(changes, ownership_.books());
        }
        friends_.step(transport, sessions, ownership_.books());
        chat_.step(transport);
    }

    /// Says who lets a player come to them from anywhere.
    [[nodiscard]] TravelPermits::MayVisit welcome_for(const PlayerSession& traveller) const {
        return [this, who = traveller.person()](const PlayerSession& host) {
            return FriendBook{ownership_.books()}.may_visit(who, host.person());
        };
    }

private:
    [[nodiscard]] std::optional<land::Refusal> refusal_of(
        const PlayerSession& from, const packets::VWFriendRequestPacket& packet,
        const SessionTable& sessions, TimePoint now) {
        return friends_.refusal_of(from, packet.deed(), sessions, ownership_.books(), now);
    }
    [[nodiscard]] static std::optional<land::Refusal> refusal_of(const PlayerSession&, const auto&,
                                                                 const SessionTable&, TimePoint) {
        return std::nullopt;
    }

    OwnershipDesk<Store>& ownership_;
    FriendsDesk friends_;
    ChatDesk chat_;
};

}  // namespace vw::server
