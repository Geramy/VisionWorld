#pragma once

#include <VWLand/People/People.hpp>
#include <VWServer/Neighbours/NeighbourPicker.hpp>
#include <VWServer/World/SessionTable.hpp>
#include <VWServer/World/WorldRules.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Neighbours/VWNeighboursPacket.hpp>
#include <VWShared/Packets/Neighbours/VWPassOnPacket.hpp>
#include <VWShared/Packets/Voice/VWVoiceStatePacket.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <vector>

namespace vw::server {

/// Tells players whose devices they may exchange voices and movements with. Where the
/// network cannot join two devices directly, it passes on what they say to each other,
/// keeping nothing of it, and only where nobody can listen on the way. Older apps never say
/// anything about voices, so they are told nothing and are nobody's neighbours.
class NeighbourDesk {
public:
    explicit NeighbourDesk(const WorldRules& rules) : passes_on_(rules.passes_on_for_neighbours) {}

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
                    visitor.has_news = false;
                    transport.send(peer, packets::VWNeighboursPacket{visitor.neighbours});
                }
            }
        }
    }

    void left(PeerId peer);

private:
    static constexpr std::chrono::milliseconds kTimeBetweenLooks{500};
    /// 8 neighbours, for each 50 packets a second, and half as much again.
    static constexpr std::size_t kPassedOnPerSecond = 600;

    struct Visitor {
        PlayerId player{};
        /// Empty before their device has said it.
        std::optional<packets::VWVoiceStatePacket::State> voice;
        /// In order.
        std::vector<PlayerId> neighbours;
        bool has_news = false;
        TimePoint second_began{};
        std::size_t passed_on = 0;
    };

    [[nodiscard]] std::optional<PeerId> receiver_of(const PlayerSession& from,
                                                    const packets::VWPassOnPacket& packet,
                                                    TimePoint now);
    void look_around(const SessionTable& sessions, const land::People& people);

    bool passes_on_;
    NeighbourPicker picker_;
    std::map<PeerId, Visitor> visitors_;
    /// Those of the last look who have neighbours.
    std::map<PlayerId, PeerId> peers_;
    TimePoint next_look_{};
};

}  // namespace vw::server
