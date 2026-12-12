#pragma once

#include <VWServer/Interest/AvatarUpdates.hpp>
#include <VWServer/Land/LandStore.hpp>
#include <VWServer/Land/LandStreamer.hpp>
#include <VWServer/Ownership/OwnershipDesk.hpp>
#include <VWServer/Presence/Doorkeeper.hpp>
#include <VWServer/Presence/PresenceNews.hpp>
#include <VWServer/Travel/WaitingTravels.hpp>
#include <VWServer/Weather/WeatherStation.hpp>
#include <VWServer/World/HeightRules.hpp>
#include <VWServer/World/MoveValidator.hpp>
#include <VWServer/World/SessionTable.hpp>
#include <VWServer/World/WorldRules.hpp>
#include <VWServer/World/WorldTicks.hpp>
#include <VWShared/Core/Protocol.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Core/PacketSets.hpp>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <utility>

namespace vw::server {

/// Runs one world: takes what headsets send, decides what is true, and tells
/// each player what they can see.
template <typename Transport, typename Store = land::MemoryLandStore>
    requires std::derived_from<Transport, net::ITransport<Transport>>
class WorldServer {
public:
    /// `store` keeps who owns the land. Without one that lasts as long as the world does.
    WorldServer(Transport& transport, const WorldRules& rules,
                std::shared_ptr<Store> store = std::make_shared<Store>())
        : transport_(transport),
          rules_(rules),
          ticks_(rules.tick_rate_hz),
          move_validator_(rules),
          doorkeeper_(rules),
          avatar_updates_(rules),
          presence_news_(rules),
          land_(LandGenerator{rules.land_seed, rules.spawn}),
          land_streamer_(rules, land_),
          travel_desk_(rules),
          weather_(rules.weather, rules.tick_rate_hz),
          ownership_(std::move(store), rules.ownership, rules.spawn) {
        const auto& spot = rules.spawn.local();
        rules_.spawn = {rules.spawn.sector_x(), rules.spawn.sector_z(),
                        wire::Vec3{spot.x(), land_.height_at(rules.spawn), spot.z()}};
    }

    // The streamer holds on to the land.
    WorldServer(const WorldServer&) = delete;
    WorldServer& operator=(const WorldServer&) = delete;

    /// One step of the world.
    void step(TimePoint now) {
        receive(now);
        for (const auto peer : transport_.take_departed()) {
            forget(peer);
        }
        remove_silent(now);
        travels_.answer_ready(transport_, travel_desk_, sessions_, land_,
                              [this](PeerId peer) { return gate_for(peer); }, now);
        ticks_.advance(now);
        avatar_updates_.send_all(sessions_, ticks_.now(), [this](PeerId peer, const auto& packet) {
            transport_.send(peer, packet);
        });
        presence_news_.tell(transport_, avatar_updates_.grid(), sessions_);
        land_streamer_.stream(transport_, sessions_);
        carry_out(ownership_.step(transport_, sessions_, land_, now), now);
        if (const auto change = weather_.step(ticks_.now())) {
            for (const auto& [peer, unused] : sessions_) {
                transport_.send(peer, *change);
            }
        }
    }

    [[nodiscard]] std::size_t player_count() const { return sessions_.size(); }
    /// The world's time, in steps since it began.
    [[nodiscard]] std::uint32_t tick() const { return ticks_.now(); }
    [[nodiscard]] LandStore& land() { return land_; }
    [[nodiscard]] WeatherStation& weather() { return weather_; }
    [[nodiscard]] OwnershipDesk<Store>& ownership() { return ownership_; }

private:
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
        meet_arrivals(now);
        meet(from, now);
        if (!doorkeeper_.knows(from) || sessions_.find(from) != nullptr) {
            return;
        }
        if (hello.protocol_version() != kProtocolVersion) {
            transport_.send(from, packets::VWVersionRefusedPacket{kProtocolVersion});
            return;
        }
        const auto person = doorkeeper_.admits(from, now)
            ? ownership_.arrive(from, doorkeeper_.person_of(from), transport_.device_of(from),
                                hello.display_name())
            : land::Refusal::Busy;
        if (!person) {
            end_visit(from);
            return;
        }
        auto& joined = sessions_.join(from, hello.display_name(), rules_.spawn, now);
        joined.set_person(*person);
        transport_.send(from, packets::VWWelcomePacket{joined.player(), rules_.tick_rate_hz,
                                                       rules_.spawn, *person});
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
        if (budget &&
            ownership_.may_go(from, session->avatar().position(), move.position(), land_) &&
            (!rules_.checks_height ||
             HeightRules::allow(*session, move, land_.known_height_at(move.position()), now))) {
            session->accept(move, now, *budget);
        }
    }

    void handle(PeerId from, const packets::VWTravelRequestPacket& request, TimePoint now) {
        if (auto* session = sessions_.find(from)) {
            session->heard_at(now);
            travels_.put(from, request);
        }
    }

    void handle(PeerId from, const packets::VWLandOverviewRequestPacket& question, TimePoint now) {
        if (auto* session = sessions_.find(from)) {
            session->heard_at(now);
            land_streamer_.ask(*session, question);
        }
    }

    /// Says whether the land lets a player in.
    [[nodiscard]] StandingPlace::MayEnter gate_for(PeerId peer) {
        return [this, peer](const auto& at) { return ownership_.may_enter(peer, at, land_); };
    }

    template <typename Packet>
        requires requires(const Packet& packet) { packet.request(); }
    void handle(PeerId from, const Packet& packet, TimePoint now) {
        if (auto* session = sessions_.find(from)) {
            session->heard_at(now);
            if (const auto answer = ownership_.ask(from, packet, now)) {
                transport_.send(from, *answer);
            }
        }
    }

    void carry_out(const typename OwnershipDesk<Store>::Orders& orders, TimePoint now) {
        for (const auto peer : orders.end_visits) {
            end_visit(peer);
        }
        for (const auto& [peer, way_out] : orders.put_out) {
            if (auto* session = sessions_.find(peer)) {
                travel_desk_.put_out(*session, way_out, sessions_, land_, gate_for(peer), now);
            }
        }
    }

    /// A connection is good for one visit, so whoever comes back has to connect again.
    void end_visit(PeerId peer) {
        forget(peer);
        transport_.drop(peer);
    }

    void forget(PeerId peer) {
        sessions_.leave(peer);
        ownership_.left(peer);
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
    WorldTicks ticks_;
    MoveValidator move_validator_;
    Doorkeeper doorkeeper_;
    AvatarUpdates avatar_updates_;
    PresenceNews presence_news_;
    LandStore land_;
    LandStreamer land_streamer_;
    TravelDesk travel_desk_;
    WaitingTravels travels_;
    WeatherStation weather_;
    OwnershipDesk<Store> ownership_;
    SessionTable sessions_;
};

}  // namespace vw::server
