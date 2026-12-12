#pragma once

#include <VWServer/Interest/AvatarUpdates.hpp>
#include <VWServer/Land/LandStore.hpp>
#include <VWServer/Land/LandStreamer.hpp>
#include <VWServer/Presence/Doorkeeper.hpp>
#include <VWServer/Presence/PresenceNews.hpp>
#include <VWServer/Travel/TravelDesk.hpp>
#include <VWServer/Weather/WeatherStation.hpp>
#include <VWServer/World/HeightRules.hpp>
#include <VWServer/World/MoveValidator.hpp>
#include <VWServer/World/SessionTable.hpp>
#include <VWServer/World/WorldRules.hpp>
#include <VWShared/Core/Protocol.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Core/PacketSets.hpp>

#include <algorithm>
#include <chrono>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>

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
          doorkeeper_(rules),
          avatar_updates_(rules),
          presence_news_(rules),
          land_(LandGenerator{rules.land_seed, rules.spawn}),
          land_streamer_(rules, land_),
          travel_desk_(rules),
          weather_(rules.weather, rules.tick_rate_hz) {
        const auto& spot = rules.spawn.local();
        rules_.spawn = {rules.spawn.sector_x(), rules.spawn.sector_z(),
                        wire::Vec3{spot.x(), land_.height_at(rules.spawn), spot.z()}};
    }

    // The streamer holds on to the land.
    WorldServer(const WorldServer&) = delete;
    WorldServer& operator=(const WorldServer&) = delete;

    /// One step of the world. When the last one was long ago, the world's time jumps
    /// ahead to where it should be.
    void step(TimePoint now) {
        receive(now);
        for (const auto peer : transport_.take_departed()) {
            forget(peer);
        }
        remove_silent(now);
        tick_ = std::max(tick_ + 1, tick_due_at(now));
        avatar_updates_.send_all(sessions_, tick_, [this](PeerId peer, const auto& packet) {
            transport_.send(peer, packet);
        });
        presence_news_.tell(transport_, avatar_updates_.grid(), sessions_);
        land_streamer_.stream(transport_, sessions_);
        if (const auto change = weather_.step(tick_)) {
            for (const auto& [peer, unused] : sessions_) {
                transport_.send(peer, *change);
            }
        }
    }

    [[nodiscard]] std::size_t player_count() const { return sessions_.size(); }
    /// The world's time, in steps since it began.
    [[nodiscard]] std::uint32_t tick() const { return tick_; }
    [[nodiscard]] LandStore& land() { return land_; }
    [[nodiscard]] WeatherStation& weather() { return weather_; }

private:
    /// Everyone's clock follows the ticks, so they must not fall behind real time.
    [[nodiscard]] std::uint32_t tick_due_at(TimePoint now) {
        const auto started_at = started_at_.value_or(now);
        started_at_ = started_at;
        return 1 + static_cast<std::uint32_t>((now - started_at) * rules_.tick_rate_hz /
                                              std::chrono::seconds{1});
    }

    void receive(TimePoint now) {
        transport_.poll([&](PeerId from, packets::Channel channel, ByteView frame) {
            packets::ServerDispatcher::dispatch(
                channel, frame, [&](const auto& packet) { handle(from, packet, now); });
        });
        meet_arrivals(now);
    }

    void meet_arrivals(TimePoint now) {
        for (const auto peer : transport_.take_arrived()) {
            meet(peer, now);
        }
    }

    void meet(PeerId peer, TimePoint now) {
        for (const auto unwanted : doorkeeper_.arrived(peer, transport_.origin_of(peer), now)) {
            end_visit(unwanted);
        }
    }

    /// An honest app sends one good proof at most, so anything else ends the visit. That
    /// also keeps it at one check for each connection.
    void handle(PeerId from, const packets::VWPersonProofPacket& packet, TimePoint now) {
        meet_arrivals(now);
        meet(from, now);
        if (!doorkeeper_.knows(from)) {
            return;
        }
        if (doorkeeper_.awaits_proof(from) && transport_.vouches_for(from, packet.proof())) {
            doorkeeper_.recognise(from, packet.proof().person);
        } else {
            end_visit(from);
        }
    }

    void handle(PeerId from, const packets::VWHelloPacket& hello, TimePoint now) {
        if (hello.protocol_version() != kProtocolVersion || sessions_.find(from) != nullptr) {
            return;
        }
        meet_arrivals(now);
        meet(from, now);
        if (!doorkeeper_.knows(from)) {
            return;
        }
        if (!doorkeeper_.admits(from, now)) {
            end_visit(from);
            return;
        }
        const auto& joined = sessions_.join(from, hello.display_name(), rules_.spawn, now);
        transport_.send(from, packets::VWWelcomePacket{joined.player(), rules_.tick_rate_hz,
                                                       rules_.spawn});
        for (const auto& sky : weather_.forecast()) {
            transport_.send(from, sky);
        }
    }

    void handle(PeerId from, const packets::VWLeavePacket&, TimePoint) {
        end_visit(from);
    }

    void handle(PeerId from, const packets::VWMovePacket& packet, TimePoint now) {
        auto* session = sessions_.find(from);
        if (session == nullptr) {
            return;
        }
        session->heard_at(now);
        const auto& move = packet.move();
        const auto budget = move_validator_.budget_after(*session, move, now);
        if (budget && has_footing_after(*session, move, now)) {
            session->accept(move, now, *budget);
        }
    }

    /// Keeps the new footing when the player can be at the height they say.
    bool has_footing_after(PlayerSession& session, const wire::Move& move, TimePoint now) {
        if (!rules_.checks_height) {
            return true;
        }
        const auto footing = HeightRules::after(
            session.footing(), session.last_moved_at(), move.position().local().y(),
            land_.height_at(move.position()), session.avatar().scale(), now);
        session.set_footing(footing.value_or(session.footing()));
        return footing.has_value();
    }

    void handle(PeerId from, const packets::VWTravelRequestPacket& request, TimePoint now) {
        if (auto* session = sessions_.find(from)) {
            session->heard_at(now);
            transport_.send(from, travel_desk_.answer(*session, request, sessions_, land_, now));
        }
    }

    void handle(PeerId from, const packets::VWLandOverviewRequestPacket& question, TimePoint now) {
        if (auto* session = sessions_.find(from)) {
            session->heard_at(now);
            land_streamer_.ask(*session, question);
        }
    }

    /// A connection is good for one visit, so whoever comes back has to connect again.
    void end_visit(PeerId peer) {
        forget(peer);
        transport_.drop(peer);
    }

    void forget(PeerId peer) {
        sessions_.leave(peer);
        doorkeeper_.left(peer);
    }

    void remove_silent(TimePoint now) {
        for (const auto peer : doorkeeper_.late_guests(now)) {
            end_visit(peer);
        }
        for (const auto peer : sessions_.peers_silent_since(now - rules_.idle_timeout)) {
            end_visit(peer);
        }
    }

    Transport& transport_;
    WorldRules rules_;
    MoveValidator move_validator_;
    Doorkeeper doorkeeper_;
    AvatarUpdates avatar_updates_;
    PresenceNews presence_news_;
    LandStore land_;
    LandStreamer land_streamer_;
    TravelDesk travel_desk_;
    WeatherStation weather_;
    SessionTable sessions_;
    std::optional<TimePoint> started_at_;
    std::uint32_t tick_ = 0;
};

}  // namespace vw::server
