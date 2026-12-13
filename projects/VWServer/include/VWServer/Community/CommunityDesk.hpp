#pragma once

#include <VWFiles/Shelf/MemoryShelf.hpp>
#include <VWInventory/Storage/MemoryInventoryStore.hpp>
#include <VWServer/Chat/ChatDesk.hpp>
#include <VWServer/Files/FileDesk.hpp>
#include <VWServer/Files/ModelCare.hpp>
#include <VWServer/Friends/FriendsDesk.hpp>
#include <VWServer/Inventory/InventoryDesk.hpp>
#include <VWServer/Looks/LookDesk.hpp>
#include <VWServer/Neighbours/NeighbourDesk.hpp>
#include <VWServer/Ownership/OwnershipDesk.hpp>
#include <VWServer/Travel/TravelPermits.hpp>
#include <VWServer/World/SessionTable.hpp>
#include <VWServer/World/WorldRules.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Objects/ModelWire.hpp>
#include <VWShared/Packets/Friends/VWFriendRequestPacket.hpp>
#include <VWShared/Packets/Land/VWLandAnswerPacket.hpp>
#include <VWShared/Packets/Neighbours/VWPassOnPacket.hpp>
#include <VWShared/Packets/Voice/VWVoiceStatePacket.hpp>

#include <chrono>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace vw::server {

/// What players ask of the people who run the world and of one another. The ownership desk
/// keeps it all in order, as it knows who everyone is.
template <typename Store, typename MailStore,
          typename Inventories = inventory::MemoryInventoryStore,
          typename Files = files::MemoryShelf>
class CommunityDesk {
public:
    /// `ownership` must outlive this.
    CommunityDesk(OwnershipDesk<Store>& ownership, std::shared_ptr<MailStore> mail,
                  const WorldRules& rules,
                  std::shared_ptr<Inventories> inventories = std::make_shared<Inventories>(),
                  std::shared_ptr<Files> files = std::make_shared<Files>())
        : ownership_(ownership),
          friends_(rules),
          chat_(std::move(mail), rules.chat),
          inventories_(std::move(inventories), rules),
          files_(std::move(files), rules.files),
          models_(rules.files.models.unused_for),
          neighbours_(rules) {}

    /// Someone enters, whose session says who they are.
    template <typename Transport>
    void arrived(net::ITransport<Transport>& transport, PlayerSession& session) {
        if (session.person() != PersonId{}) {
            looks_.arrived(transport, session, ownership_.books());
        }
    }
    void left(PeerId peer) {
        friends_.left(peer);
        chat_.left(peer);
        inventories_.left(peer);
        files_.left(peer);
        neighbours_.left(peer);
    }

    /// Takes what a player in the world asks for.
    template <typename Transport, typename Packet>
    void hear(net::ITransport<Transport>& transport, const PlayerSession& from,
              const Packet& packet, const SessionTable& sessions, const LandStore&,
              TimePoint now) {
        const auto& people = ownership_.books().people;
        if constexpr (requires { inventories_.hear(transport, from, packet, people, now); }) {
            if (const auto refusal = refusal_of(packet)) {
                transport.send(from.peer(),
                               packets::VWLandAnswerPacket::refused(packet.request(), *refusal));
                return;
            }
            inventories_.hear(transport, from, packet, people, now);
        } else if constexpr (requires {
                                 files_.hear(transport, from, packet, ownership_.books());
                             }) {
            files_.hear(transport, from, packet, ownership_.books());
        } else if (const auto refusal = refusal_of(from, packet, sessions, now)) {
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
              const LandStore&, TimePoint now) {
        chat_.hear(transport, from, packet, sessions, ownership_.books().people, now);
    }
    template <typename Transport>
    void hear(net::ITransport<Transport>&, const PlayerSession& from,
              const packets::VWChatReadPacket& packet, const SessionTable&, const LandStore&,
              TimePoint) {
        chat_.hear(from, packet);
    }
    /// Takes what a player in the world builds on `ground`.
    template <typename Transport>
    void hear(net::ITransport<Transport>& transport, const PlayerSession& from,
              const packets::VWThingRequestPacket& packet, const SessionTable&,
              const LandStore& ground, TimePoint now) {
        if (const auto answer = ownership_.build(from, packet, ground, now)) {
            transport.send(from.peer(), *answer);
        }
    }

    template <typename Transport>
    void hear(net::ITransport<Transport>& transport, const PlayerSession& from,
              const packets::VWChatReportPacket& packet, const SessionTable&, const LandStore&,
              TimePoint now) {
        chat_.hear(transport, from, packet, ownership_.books().people, now);
    }
    /// Takes how they want to speak and hear, and what is for a neighbour.
    template <typename Transport>
    void hear(net::ITransport<Transport>&, const PlayerSession& from,
              const packets::VWVoiceStatePacket& packet, const SessionTable&, const LandStore&,
              TimePoint) {
        neighbours_.hear(from, packet);
    }
    template <typename Transport>
    void hear(net::ITransport<Transport>& transport, const PlayerSession& from,
              const packets::VWPassOnPacket& packet, const SessionTable&, const LandStore&,
              TimePoint now) {
        neighbours_.pass_on(transport, from, packet, now);
    }

    /// One step of the world, after that of the ownership desk, which returned `orders`.
    template <typename Transport>
    void step(net::ITransport<Transport>& transport, SessionTable& sessions,
              const typename OwnershipDesk<Store>::Orders& orders, TimePoint now) {
        for (const auto& changes : orders.stored) {
            friends_.note(changes, ownership_.books());
            looks_.note(transport, changes, ownership_.books(), sessions);
            files_.note(transport, changes, ownership_.books());
            for (const auto person : changes ? changes->people.people.gone : kNobody) {
                chat_.forget_all_of(person);
                inventories_.clear_after(person);
                models_.look_now();
            }
        }
        for (const auto& order : chat_.take_orders()) {
            if (ownership_.carries_out(order)) {
                chat_.finish(order);
            }
        }
        friends_.step(transport, sessions, ownership_.books());
        chat_.step(transport, sessions, ownership_.books().people, now);
        inventories_.step(transport, ownership_.books().people, now);
        files_.step(transport, ownership_.records(), sessions, now);
        models_.step(ownership_.records(), inventories_, files_, now);
        neighbours_.step(transport, sessions, ownership_.books().people, now);
    }

    /// Says who lets a player come to them from anywhere.
    [[nodiscard]] TravelPermits::MayVisit welcome_for(const PlayerSession& traveller) const {
        return [this, who = traveller.person()](const PlayerSession& host) {
            return FriendBook{ownership_.books()}.may_visit(who, host.person());
        };
    }

    /// Waits until all that was asked is stored. False when that takes too long.
    [[nodiscard]] bool finish(std::chrono::milliseconds timeout) {
        return ownership_.finish(timeout) && chat_.finish(timeout) &&
               inventories_.finish(timeout);
    }

private:
    /// Nobody keeps a model that is not in the world.
    [[nodiscard]] std::optional<land::Refusal> refusal_of(
        const packets::VWInventoryRequestPacket& packet) const {
        const auto* keep = std::get_if<inventory::KeepItem>(&packet.deed());
        const auto model = keep != nullptr && keep->kind == inventory::EntryKind::Thing
                               ? packets::ModelWire::read_bytes(keep->content)
                               : std::nullopt;
        return model ? land::ModelUse{ownership_.books()}.objection_to(*model) : std::nullopt;
    }
    [[nodiscard]] static std::optional<land::Refusal> refusal_of(const auto&) { return std::nullopt; }

    [[nodiscard]] std::optional<land::Refusal> refusal_of(
        const PlayerSession& from, const packets::VWFriendRequestPacket& packet,
        const SessionTable& sessions, TimePoint now) {
        return friends_.refusal_of(from, packet.deed(), sessions, ownership_.books(), now);
    }
    [[nodiscard]] static std::optional<land::Refusal> refusal_of(const PlayerSession&, const auto&,
                                                                 const SessionTable&, TimePoint) {
        return std::nullopt;
    }

    static inline const std::vector<PersonId> kNobody;

    OwnershipDesk<Store>& ownership_;
    FriendsDesk friends_;
    ChatDesk<MailStore> chat_;
    LookDesk looks_;
    InventoryDesk<Inventories> inventories_;
    FileDesk<Files> files_;
    ModelCare models_;
    NeighbourDesk neighbours_;
};

}  // namespace vw::server
