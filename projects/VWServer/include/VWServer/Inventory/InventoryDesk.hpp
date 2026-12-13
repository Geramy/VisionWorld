#pragma once

#include <VWInventory/Office/InventoryOffice.hpp>
#include <VWServer/Inventory/InventoryDeeds.hpp>
#include <VWServer/Inventory/InventoryPages.hpp>
#include <VWServer/Inventory/InventoryVisitor.hpp>
#include <VWLand/People/People.hpp>
#include <VWServer/Presence/ArrivalLimit.hpp>
#include <VWServer/World/WorldRules.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Inventory/VWGiftsPacket.hpp>
#include <VWShared/Packets/Inventory/VWInventoryContentPacket.hpp>
#include <VWShared/Packets/Inventory/VWInventoryLookPacket.hpp>
#include <VWShared/Packets/Inventory/VWInventoryPagePacket.hpp>
#include <VWShared/Packets/Land/VWLandAnswerPacket.hpp>

#include <chrono>
#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <utility>

namespace vw::server {

/// Shows players their inventory, as far as their headset looks at it, and takes what they
/// want to do with it. Storing happens on another thread.
template <typename Store>
class InventoryDesk {
public:
    InventoryDesk(std::shared_ptr<Store> store, const WorldRules& rules)
        : office_(std::move(store)),
          request_limit_(rules.inventory_requests_in_a_row, rules.time_per_inventory_request) {
        clear_after(PersonId{});  // What the last server had no time for.
    }

    template <typename Transport>
    void hear(net::ITransport<Transport>&, const PlayerSession& from,
              const packets::VWInventoryLookPacket& packet, const land::People&,
              TimePoint) {
        auto& visitor = visitor_at(from);
        visitor.look = packet.request();
        visitor.what = packet.what();
        visitor.starts_over = true;
    }
    template <typename Transport>
    void hear(net::ITransport<Transport>& transport, const PlayerSession& from,
              const packets::VWInventoryRequestPacket& packet, const land::People& people,
              TimePoint now) {
        take(transport, from,
             packets::VWInventoryRequestPacket{packet.request(),
                                               Deeds::with_place(packet.deed(), from)},
             people, now);
    }
    template <typename Transport>
    void hear(net::ITransport<Transport>& transport, const PlayerSession& from,
              const packets::VWInventoryReadPacket& packet, const land::People& people,
              TimePoint now) {
        take(transport, from, packet, people, now);
    }

    void left(PeerId peer) {
        const auto found = visitors_.find(peer);
        if (found != visitors_.end()) {
            if (found->second.is_open) {
                office_.close(found->second.person);
            }
            visitors_.erase(found);
        }
    }

    /// `take_unused` later tells which of these nobody keeps.
    void find_unused(std::vector<things::ModelForm> models) { office_.find_unused(std::move(models)); }
    [[nodiscard]] auto take_unused() { return std::exchange(unused_, {}); }
    /// For someone who is no more.
    void clear_after(PersonId gone) { office_.clear_after(gone); }

    /// One step of the world. `people` are those who are stored.
    template <typename Transport>
    void step(net::ITransport<Transport>& transport, const land::People& people, TimePoint now) {
        for (const auto& news : office_.settle()) {
            std::visit([&](const auto& one) { take_news(transport, one, people); }, news);
        }
        for (auto& [peer, visitor] : visitors_) {
            if (!visitor.is_open && people.people().contains(visitor.person)) {
                visitor.is_open = true;
                office_.open(visitor.person);
            }
            const auto* ledger = visitor.is_open ? office_.find(visitor.person) : nullptr;
            if (ledger == nullptr) {
                continue;
            }
            for (const auto& waiting : std::exchange(visitor.waiting, {})) {
                std::visit([&](const auto& packet) {
                    carry_out(transport, peer, visitor, packet, people);
                }, waiting);
            }
            show_gifts(transport, peer, visitor, *ledger, people);
            show(transport, peer, visitor, InventoryPages{*ledger, people}, now);
        }
    }

    /// False when storing everything takes too long.
    [[nodiscard]] bool finish(std::chrono::milliseconds timeout) { return office_.finish(timeout); }

private:
    using Office = inventory::InventoryOffice<Store>;
    using Deeds = InventoryDeeds<Office>;
    using Answer = packets::VWLandAnswerPacket;

    struct Asked {
        PeerId peer{};
        std::uint32_t request = 0;
    };

    static constexpr std::size_t kMostWaiting = 20;
    static constexpr int kPagesPerStep = 4;
    /// See `PresenceNews`.
    static constexpr std::size_t kMaxWaitingBytes = std::size_t{64} * 1024;

    InventoryVisitor& visitor_at(const PlayerSession& from) {
        auto& visitor = visitors_[from.peer()];
        visitor.person = from.person();
        return visitor;
    }

    template <typename Transport, typename Packet>
    void take(net::ITransport<Transport>& transport, const PlayerSession& from,
              const Packet& packet, const land::People& people, TimePoint now) {
        const auto refuse = [&](land::Refusal why) {
            transport.send(from.peer(), Answer::refused(packet.request(), why));
        };
        if (from.person() == PersonId{}) {
            return refuse(land::Refusal::NoSuchPerson);
        }
        if (!request_limit_.allows(std::to_string(static_cast<std::uint64_t>(from.person())), now)) {
            return refuse(land::Refusal::TooOften);
        }
        auto& visitor = visitor_at(from);
        if (visitor.is_open && office_.find(visitor.person) != nullptr) {
            carry_out(transport, from.peer(), visitor, packet, people);
        } else if (visitor.waiting.size() < kMostWaiting) {
            visitor.waiting.emplace_back(packet);
        } else {
            refuse(land::Refusal::Busy);
        }
    }

    template <typename Transport, typename Packet>
    void carry_out(net::ITransport<Transport>& transport, PeerId peer,
                   const InventoryVisitor& visitor, const Packet& packet,
                   const land::People& people) {
        const auto ticket = begin(visitor.person, packet, people);
        if (ticket) {
            asked_.emplace(*ticket, Asked{.peer = peer, .request = packet.request()});
        } else {
            transport.send(peer, Answer::refused(packet.request(), ticket.refusal()));
        }
    }
    [[nodiscard]] auto begin(PersonId person, const packets::VWInventoryRequestPacket& packet,
                             const land::People& people) {
        // Wall-clock time, as it is stored.
        const auto now =
            std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
        return Deeds{office_, people, person, now}.carry_out(packet.deed());
    }
    [[nodiscard]] auto begin(PersonId person, const packets::VWInventoryReadPacket& packet,
                             const land::People&) {
        return office_.read(person, packet.item());
    }

    template <typename Transport>
    void take_news(net::ITransport<Transport>&, const inventory::InventoryReady& ready,
                   const land::People&) {
        for (auto& [peer, visitor] : visitors_) {
            if (visitor.person == ready.owner) {
                visitor.starts_over = true;
                visitor.gifts_shown.reset();
            }
        }
    }
    template <typename Transport>
    void take_news(net::ITransport<Transport>& transport,
                   const inventory::RequestSettled& settled, const land::People& people) {
        answer(transport, settled.ticket, [&](std::uint32_t request) {
            return settled.outcome ? Answer::done(request, Deeds::made_by(**settled.outcome))
                                   : Answer::refused(request, settled.outcome.refusal());
        });
        if (const auto* ledger = office_.find(settled.owner)) {
            for (auto& [peer, visitor] : visitors_) {
                if (visitor.person == settled.owner) {
                    InventoryPages{*ledger, people}.note(visitor, settled);
                }
            }
        }
    }
    template <typename Transport>
    void take_news(net::ITransport<Transport>& transport, const inventory::WasRead& read,
                   const land::People&) {
        answer(transport, read.ticket, [&](std::uint32_t request) {
            return packets::VWInventoryContentPacket{request, read.bytes};
        });
    }

    void take_news(auto&, const inventory::FoundUnused& found, const land::People&) {
        unused_ = found.models;
    }

    /// Does nothing when the one who asked has left.
    template <typename Transport, typename Make>
    void answer(net::ITransport<Transport>& transport, inventory::Ticket ticket, Make&& make) {
        const auto found = asked_.find(ticket);
        if (found != asked_.end()) {
            if (visitors_.contains(found->second.peer)) {
                transport.send(found->second.peer, make(found->second.request));
            }
            asked_.erase(found);
        }
    }

    template <typename Transport>
    static void show_gifts(net::ITransport<Transport>& transport, PeerId peer,
                           InventoryVisitor& visitor, const inventory::InventoryLedger& ledger,
                           const land::People& people) {
        if (visitor.gifts_shown != ledger.gift_changes()) {
            visitor.gifts_shown = ledger.gift_changes();
            transport.send(peer, packets::VWGiftsPacket{InventoryPages{ledger, people}.gifts()});
        }
    }

    template <typename Transport>
    static void show(net::ITransport<Transport>& transport, PeerId peer, InventoryVisitor& visitor,
                     const InventoryPages& pages, TimePoint now) {
        for (int i = 0; i < kPagesPerStep && transport.unsent_bytes(peer) < kMaxWaitingBytes; ++i) {
            auto page = pages.next(visitor, now);
            if (!page) {
                return;
            }
            transport.send(peer, packets::VWInventoryPagePacket{*std::move(page)});
        }
    }

    Office office_;
    ArrivalLimit request_limit_;
    std::map<PeerId, InventoryVisitor> visitors_;
    std::map<inventory::Ticket, Asked> asked_;
    std::vector<things::ModelForm> unused_;
};

}  // namespace vw::server
