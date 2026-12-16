#pragma once

#include <VWLand/Mail/MemoryMailStore.hpp>
#include <VWServer/Community/CommunityDesk.hpp>
#include <VWServer/Interest/AvatarUpdates.hpp>
#include <VWServer/Interest/PoseUpdates.hpp>
#include <VWServer/Land/LandStore.hpp>
#include <VWServer/Land/LandStreamer.hpp>
#include <VWServer/Loose/LooseKeeper.hpp>
#include <VWServer/Ownership/OwnershipDesk.hpp>
#include <VWServer/Presence/Doorkeeper.hpp>
#include <VWServer/Presence/KeptPlaces.hpp>
#include <VWServer/Presence/PresenceNews.hpp>
#include <VWServer/Scripting/ScriptKeeper.hpp>
#include <VWServer/Travel/WaitingTravels.hpp>
#include <VWServer/Weather/WeatherStation.hpp>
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
#include <vector>

namespace vw::server {

/// Runs one world: takes what headsets send, decides what is true, and tells
/// each player what they can see.
template <typename Transport, typename Store = land::MemoryLandStore,
          typename MailStore = land::MemoryMailStore,
          typename Inventories = inventory::MemoryInventoryStore, typename Files = files::MemoryShelf>
    requires std::derived_from<Transport, net::ITransport<Transport>>
class WorldServer {
public:
    /// The stores keep land, unread mail, inventories and files. Without them that ends with the world.
    WorldServer(Transport& transport, const WorldRules& rules,
                std::shared_ptr<Store> store = std::make_shared<Store>(),
                std::shared_ptr<MailStore> mail = std::make_shared<MailStore>(),
                std::shared_ptr<Inventories> inventories = std::make_shared<Inventories>(),
                std::shared_ptr<Files> files = std::make_shared<Files>())
        : transport_(transport), rules_(rules), ticks_(rules.tick_rate_hz, rules.began_at),
          move_validator_(rules), doorkeeper_(rules), avatar_updates_(rules),
          presence_news_(rules), land_(rules.land), land_streamer_(rules, land_), loose_(land_),
          travel_desk_(rules), weather_(rules.weather, rules.tick_rate_hz),
          ownership_(std::move(store), rules.ownership, rules.spawn),
          community_(ownership_, std::move(mail), rules, std::move(inventories), files),
          sessions_(rules_.server_number), scripts_(loose_, sessions_) {
        rules_.spawn = at_height(rules.spawn, land_.height_at(rules.spawn));
        if (files) {
            auto meshes = std::make_shared<loose::ModelMeshBank>(
                [shelf = std::move(files)](const Sha256::Digest& hash) { return shelf->read(hash); });
            ownership_.set_meshes(meshes);
            scripts_.set_meshes(meshes);
            loose_.set_meshes(std::move(meshes));
        }
        ownership_.set_part_masks([this](ThingId id) { return scripts_.anims().disabled_parts_mask(id); });
        loose_.load_things(ownership_.books());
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
        end_visits(doorkeeper_.late_guests(now));
        end_visits(sessions_.peers_silent_since(now - rules_.idle_timeout));
        travels_.answer_ready(transport_, travel_desk_, sessions_, land_,
                              [this](PeerId peer, const PlayerSession& traveller) {
                                  return TravelPermits{gate_for(peer),
                                                       community_.welcome_for(traveller)};
                              }, now);
        ticks_.advance(now);
        const auto send = [this](PeerId peer, const auto& packet) { transport_.send(peer, packet); };
        avatar_updates_.send_all(sessions_, ticks_.now(), send);
        pose_updates_.send_all(avatar_updates_.grid(), ticks_.now(), ownership_.books().people, send);
        presence_news_.tell(transport_, avatar_updates_.grid(), sessions_);
        land_streamer_.stream(transport_, sessions_);
        const auto orders = ownership_.step(transport_, sessions_, land_, now);
        loose_.sync_things(orders.stored, ownership_.books());
        scripts_.sync_things(orders.stored);
        carry_out(orders, now);
        community_.step(transport_, sessions_, orders, now);
        weather_.tell(transport_, sessions_, ticks_.now());
        scripts_.step(1.0 / static_cast<double>(rules_.tick_rate_hz));
        scripts_.broadcast_anims(transport_);
        scripts_.poll_ai(transport_);
        loose_.step(transport_, sessions_, ticks_.now());
    }

    [[nodiscard]] std::size_t player_count() const { return sessions_.size(); }
    /// The world's time, in steps since it began.
    [[nodiscard]] std::uint32_t tick() const { return ticks_.now(); }
    [[nodiscard]] LandStore& land() { return land_; }
    [[nodiscard]] WeatherStation& weather() { return weather_; }
    [[nodiscard]] OwnershipDesk<Store>& ownership() { return ownership_; }
    [[nodiscard]] LooseKeeper<Transport>& loose() { return loose_; }
    [[nodiscard]] ScriptKeeper<Transport>& scripts() { return scripts_; }
    /// Waits until all that was asked is stored. False when that takes too long.
    [[nodiscard]] bool finish(std::chrono::milliseconds timeout) { return community_.finish(timeout); }
private:
    void receive(TimePoint now) {
        transport_.poll([&](PeerId from, packets::Channel channel, ByteView frame) {
            packets::ServerDispatcher::dispatch(channel, frame, [&](const auto& packet) { handle(from, packet, now); });
        });
        meet_arrivals();
    }
    /// Returns false for someone who may not stay.
    bool meet_arrivals(std::optional<PeerId> speaker = std::nullopt) {
        end_visits(doorkeeper_.meet(transport_, speaker));
        return speaker && doorkeeper_.knows(*speaker);
    }
    void handle(PeerId from, const packets::VWPersonProofPacket& packet, TimePoint) {
        if (meet_arrivals(from) && !doorkeeper_.believes(transport_, from, packet.proof())) end_visit(from);
    }

    void handle(PeerId from, const packets::VWHelloPacket& hello, TimePoint now) {
        if (!meet_arrivals(from) || sessions_.find(from) != nullptr) {
            return;
        }
        if (hello.protocol_version() != kProtocolVersion) {
            transport_.send(from, packets::VWVersionRefusedPacket{kProtocolVersion});
            return;
        }
        const auto person = rules_.runs(rules_.spawn) && doorkeeper_.admits(from, now)
            ? ownership_.arrive(from, doorkeeper_.person_of(from), transport_.device_of(from), hello.display_name())
            : land::Refusal::Busy;
        if (!person) {
            if (person.refusal() == land::Refusal::Suspended &&
                hello.protocol_version() >= packets::VWSuspendedPacket::kSinceVersion) {
                transport_.send(from, packets::VWSuspendedPacket{ownership_.records().suspension_of(
                                          doorkeeper_.person_of(from), transport_.device_of(from))});
            } else {
                end_visit(from);
            }
            return;
        }
        for (const auto earlier : doorkeeper_.earlier_visits_of(from)) {
            forget(earlier);
            doorkeeper_.see_out(transport_, earlier, now);
        }
        auto& joined = sessions_.join(from, hello.display_name(), rules_.spawn, now);
        joined.set_person(*person);
        const auto kept = kept_places_.take(doorkeeper_.person_of(from), ticks_.now());
        transport_.send(from, travel_desk_.let_in(joined, kept, sessions_, land_, gate_for(from), now));
        community_.arrived(transport_, joined);
        weather_.greet(transport_, from);
        scripts_.greet(transport_, from);
    }

    void handle(PeerId from, const packets::VWLeavePacket&, TimePoint) { end_visit(from); }
    /// What only someone in the world may send.
    void handle(PeerId from, const auto& packet, TimePoint now) {
        if (auto* session = sessions_.hear(from, now)) { take(*session, packet, now); }
    }
    template <typename Packet>
        requires (std::same_as<Packet, packets::VWMovePacket> ||
                  std::same_as<Packet, packets::VWSecondJumpMovePacket>)
    void take(PlayerSession& from, const Packet& packet, TimePoint now) {
        const auto& move = packet.move();
        if (scripts_.anims().is_seated(from.player())) {
            if (from.is_newer(move.sequence()) && rules_.runs(move.position())) {
                from.accept(move, now, from.travel_budget());
                sessions_.has_moved(from);
            }
            return;
        }
        const auto budget = move_validator_.budget_after(from, move, now);
        if (budget && ownership_.may_go(from.peer(), from.avatar().position(), move.position(), land_) &&
            (!rules_.checks_height || ownership_.may_be(from, move, land_, now, packet.first_arc_ms(), packet.jump_age_ms()))) {
            from.accept(move, now, *budget);
            sessions_.has_moved(from);
        }
    }

    void take(const PlayerSession& from, const packets::VWCompanionRequestPacket& request, TimePoint now) {
        sessions_.request_companion(from, request.spawns(), land_, gate_for(from.peer()), now);
    }
    void take(const PlayerSession& from, const packets::VWPosePacket& packet, TimePoint) {
        pose_updates_.hear(from, packet.body(), ticks_.now());
    }
    void take(const PlayerSession& from, const packets::VWTravelRequestPacket& request, TimePoint) {
        if (!travels_.put(from.peer(), request))
            transport_.send(from.peer(), TravelDesk::reply(request, from, packets::TravelResult::TooSoon));
    }
    void take(PlayerSession& from, const packets::VWLandOverviewRequestPacket& question, TimePoint) {
        land_streamer_.ask(from, question);
    }
    void take(const PlayerSession& from, const auto& packet, TimePoint now) {
        if constexpr (LoosePacket<decltype(packet)>) loose_.hear(from, packet);
        else if constexpr (std::same_as<std::remove_cvref_t<decltype(packet)>, packets::VWScriptRequestPacket>)
            scripts_.hear(transport_, from, packet, ownership_);
        else if constexpr (std::same_as<std::remove_cvref_t<decltype(packet)>, packets::VWThingClickPacket>)
            scripts_.hear_click(transport_, from, packet, ownership_);
        else community_.hear(transport_, from, packet, sessions_, land_, now);
    }
    /// Says whether the land lets a player in.
    [[nodiscard]] StandingPlace::MayEnter gate_for(PeerId peer) {
        return [this, peer](const auto& at) { return rules_.runs(at) && ownership_.may_enter(peer, at, land_); };
    }

    void carry_out(const typename OwnershipDesk<Store>::Orders& orders, TimePoint now) {
        end_visits(orders.end_visits);
        for (const auto& [peer, way_out] : orders.put_out)
            if (auto* session = sessions_.find(peer))
                travel_desk_.put_out(*session, way_out, sessions_, land_, gate_for(peer), now);
    }

    void end_visit(PeerId peer) { forget(peer); transport_.drop(peer); }
    void end_visits(const std::vector<PeerId>& peers) { for (const auto peer : peers) { end_visit(peer); } }
    void forget(PeerId peer) {
        const auto* session = sessions_.find(peer);
        const auto player = session != nullptr ? session->player() : PlayerId{};
        kept_places_.keep(doorkeeper_.person_of(peer), session, ticks_.now());
        sessions_.leave(peer); ownership_.left(peer); community_.left(peer); doorkeeper_.left(peer); scripts_.left(peer, player);
    }

    Transport& transport_;
    WorldRules rules_;
    WorldTicks ticks_;
    MoveValidator move_validator_;
    Doorkeeper doorkeeper_;
    AvatarUpdates avatar_updates_;
    PoseUpdates pose_updates_;
    PresenceNews presence_news_;
    KeptPlaces kept_places_{rules_.tick_rate_hz};
    LandStore land_;
    LandStreamer land_streamer_;
    LooseKeeper<Transport> loose_;
    TravelDesk travel_desk_;
    WaitingTravels travels_;
    WeatherStation weather_;
    OwnershipDesk<Store> ownership_;
    CommunityDesk<Store, MailStore, Inventories, Files> community_;
    SessionTable sessions_;
    ScriptKeeper<Transport> scripts_;
};

}  // namespace vw::server
