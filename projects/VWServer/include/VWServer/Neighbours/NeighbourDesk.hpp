#pragma once

#include <VWLand/People/People.hpp>
#include <VWServer/Neighbours/NeighbourPicker.hpp>
#include <VWServer/World/SessionTable.hpp>
#include <VWServer/World/WorldRules.hpp>
#include <VWShared/Neighbours/Acquaintance.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Neighbours/VWNeighboursPacket.hpp>
#include <VWShared/Packets/Neighbours/VWPassOnPacket.hpp>
#include <VWShared/Packets/Voice/VWVoiceStatePacket.hpp>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace vw::server {

/// Tells players whose devices they may exchange voices and movements with, and has the
/// network join the devices of friends. For all others, and while it cannot, the desk passes
/// on what they say to each other, keeping nothing of it, and only where nobody can listen on
/// the way. Whoever's device never said anything about voices is nobody's neighbour.
class NeighbourDesk {
public:
    explicit NeighbourDesk(const WorldRules& rules)
        : passes_on_(rules.passes_on_for_neighbours),
          joins_friends_(rules.joins_friends) {}

    void hear(const PlayerSession& from, const packets::VWVoiceStatePacket& packet);

    /// Only for two neighbours, and not more than voices need.
    template <typename Transport>
    void pass_on(net::ITransport<Transport>& transport, const PlayerSession& from,
                 const packets::VWPassOnPacket& packet, TimePoint now) {
        const auto to = receiver_of(from, packet, now);
        if (to && transport.keeps_private(from.peer()) && transport.keeps_private(*to)) {
            transport.send(*to, packets::VWPassOnPacket{from.player(), packet.frame()});
        }
    }

    /// Looks around a few times a second. People who blocked each other are no neighbours.
    template <typename Transport>
    void step(net::ITransport<Transport>& transport, const SessionTable& sessions,
              const land::People& people, TimePoint now) {
        if (now >= next_look_) {
            next_look_ = now + kTimeBetweenLooks;
            look_around(sessions, people);
            for (auto& [peer, visitor] : visitors_) {
                if (visitor.has_news) {
                    transport.send(peer, packets::VWNeighboursPacket{visitor.neighbours});
                }
                visitor.has_news = false;
                introduce(transport, peer, visitor, people, now);
            }
        }
    }

    void left(PeerId peer);

private:
    static constexpr std::chrono::milliseconds kTimeBetweenLooks{500};
    /// Long before one ends. A device that moved to another network is found again then.
    static constexpr std::chrono::seconds kTimeBetweenIntroductions{60};
    /// When the network did not know everybody yet. Twice as long after each time, as it may
    /// never know somebody who hides their address from it.
    static constexpr std::chrono::seconds kTimeUntilRepeated{3};
    /// 8 neighbours, for each 50 packets a second, and half as much again.
    static constexpr std::size_t kPassedOnPerSecond = 600;

    struct Visitor {
        PlayerId player{};
        PersonId person{};
        /// Empty before their device has said it.
        std::optional<packets::VWVoiceStatePacket::State> voice;
        /// In order.
        std::vector<PlayerId> neighbours;
        bool has_news = false;
        /// Whom the network was told to join them with last.
        std::vector<net::Acquaintance> acquaintances;
        TimePoint next_introduction{};
        std::chrono::seconds pause = kTimeUntilRepeated;
        TimePoint second_began{};
        std::size_t passed_on = 0;
    };

    [[nodiscard]] std::optional<PeerId> receiver_of(const PlayerSession& from,
                                                    const packets::VWPassOnPacket& packet,
                                                    TimePoint now);
    /// Those neighbours whose device somebody may know: friends, and nobody else.
    [[nodiscard]] std::vector<net::Acquaintance> acquaintances_of(
        const Visitor& visitor, const land::People& people) const;

    /// At once when it is somebody else than before, also when that is nobody.
    template <typename Transport>
    void introduce(net::ITransport<Transport>& transport, PeerId peer, Visitor& visitor,
                   const land::People& people, TimePoint now) {
        auto others = acquaintances_of(visitor, people);
        const bool is_new = others != visitor.acquaintances;
        if (!is_new && (others.empty() || now < visitor.next_introduction)) {
            return;
        }
        visitor.acquaintances = std::move(others);
        const bool is_complete = transport.introduce(peer, visitor.acquaintances);
        visitor.pause = is_complete ? kTimeBetweenIntroductions
                        : is_new    ? kTimeUntilRepeated
                                    : std::min(2 * visitor.pause, kTimeBetweenIntroductions);
        visitor.next_introduction = now + visitor.pause;
    }
    void look_around(const SessionTable& sessions, const land::People& people);

    bool passes_on_;
    bool joins_friends_;
    NeighbourPicker picker_;
    std::map<PeerId, Visitor> visitors_;
    /// Those of the last look who have neighbours.
    std::map<PlayerId, PeerId> peers_;
    TimePoint next_look_{};
};

}  // namespace vw::server
