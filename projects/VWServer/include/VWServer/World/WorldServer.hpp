#pragma once

#include <VWServer/World/MoveValidator.hpp>
#include <VWServer/World/NearbyAvatars.hpp>
#include <VWServer/World/SessionTable.hpp>
#include <VWServer/World/WorldRules.hpp>
#include <VWShared/Core/Protocol.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Core/PacketSets.hpp>

#include <concepts>
#include <cstddef>
#include <cstdint>

namespace vw::server {

/// Runs one world: takes what headsets send, decides what is true, and tells
/// each player what they can see.
template <typename Transport>
    requires std::derived_from<Transport, net::ITransport<Transport>>
class WorldServer {
public:
    WorldServer(Transport& transport, const WorldRules& rules)
        : transport_(transport),
          rules_(rules),
          move_validator_(rules),
          nearby_(rules.view_distance_metres) {}

    /// One fixed step of the world.
    void step(TimePoint now) {
        receive(now);
        for (const auto peer : transport_.take_departed()) {
            remove(peer);
        }
        remove_silent_players(now);
        ++tick_;
        send_avatars();
    }

    [[nodiscard]] std::size_t player_count() const { return sessions_.size(); }

private:
    void receive(TimePoint now) {
        transport_.poll([&](PeerId from, packets::Channel channel, ByteView frame) {
            packets::ServerDispatcher::dispatch(
                channel, frame, [&](const auto& packet) { handle(from, packet, now); });
        });
    }

    void handle(PeerId from, const packets::VWHelloPacket& hello, TimePoint now) {
        if (hello.protocol_version() != kProtocolVersion || sessions_.find(from) != nullptr) {
            return;
        }
        const auto& joined = sessions_.join(from, hello.display_name(), rules_.spawn, now);
        transport_.send(from, packets::VWWelcomePacket{joined.player(), rules_.tick_rate_hz,
                                                       rules_.spawn});
        introduce(joined);
    }

    void handle(PeerId from, const packets::VWLeavePacket&, TimePoint) { remove(from); }

    void handle(PeerId from, const packets::VWMovePacket& packet, TimePoint now) {
        auto* session = sessions_.find(from);
        if (session == nullptr) {
            return;
        }
        session->heard_at(now);
        if (move_validator_.allows(*session, packet.move(), now)) {
            session->accept(packet.move(), now);
        }
    }

    void introduce(const PlayerSession& joined) {
        const packets::VWPlayerJoinedPacket newcomer{joined.player(), joined.display_name()};
        for (const auto& [peer, session] : sessions_) {
            if (peer == joined.peer()) {
                continue;
            }
            transport_.send(peer, newcomer);
            transport_.send(joined.peer(), packets::VWPlayerJoinedPacket{session.player(),
                                                                         session.display_name()});
        }
    }

    void remove(PeerId peer) {
        const auto* session = sessions_.find(peer);
        if (session == nullptr) {
            return;
        }
        const packets::VWPlayerLeftPacket left{session->player()};
        sessions_.leave(peer);
        for (const auto& [other, unused] : sessions_) {
            transport_.send(other, left);
        }
    }

    void remove_silent_players(TimePoint now) {
        for (const auto peer : sessions_.peers_silent_since(now - rules_.idle_timeout)) {
            remove(peer);
        }
    }

    void send_avatars() {
        for (const auto& [peer, session] : sessions_) {
            transport_.send(peer,
                            packets::VWAvatarsPacket{tick_, nearby_.seen_by(session, sessions_)});
        }
    }

    Transport& transport_;
    WorldRules rules_;
    MoveValidator move_validator_;
    NearbyAvatars nearby_;
    SessionTable sessions_;
    std::uint32_t tick_ = 0;
};

}  // namespace vw::server
