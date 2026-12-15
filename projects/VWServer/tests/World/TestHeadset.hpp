#pragma once

#include <VWLoose/News/LooseMoveWire.hpp>
#include <VWLoose/News/LooseWire.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>
#include <VWShared/Packets/Core/PacketSets.hpp>
#include <VWShared/Packets/Objects/VWLooseMovesPacket.hpp>
#include <VWShared/Packets/Objects/VWLooseNewsPacket.hpp>
#include <VWShared/Terrain/TerrainMap.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <map>
#include <optional>
#include <string>

namespace vw::server {

inline constexpr PeerId kServer{1000};

/// Stands in for a headset and remembers what the server told it.
class TestHeadset {
public:
    TestHeadset(net::LoopbackNetwork& network, PeerId id) : transport_(network.attach(id)) {}

    template <packets::PacketType Packet>
    void send(const Packet& packet) { transport_.send(kServer, packet); }

    void receive() {
        transport_.poll([&](PeerId, packets::Channel channel, ByteView frame) {
            EXPECT_EQ(packets::ClientDispatcher::dispatch(channel, frame, *this),
                      packets::DispatchResult::Handled);
        });
    }

    void operator()(const packets::VWWelcomePacket& packet) { player = packet.player(); }
    void operator()(const packets::VWVersionRefusedPacket& packet) {
        needed_version = packet.server_version();
    }
    void operator()(const packets::VWPlayerJoinedPacket& packet) {
        names[packet.player()] = packet.display_name();
        companions[packet.player()] = packet.companion();
    }
    void operator()(const packets::VWPlayerLeftPacket& packet) {
        names.erase(packet.player());
        companions.erase(packet.player());
    }
    void operator()(const packets::VWAvatarsPacket& packet) {
        avatars.clear();
        for (const auto& avatar : packet.avatars()) {
            avatars.emplace(PlayerId{avatar.player_id()}, avatar);
        }
    }

    void operator()(const packets::VWTerrainChunkPacket& packet) { land.put(packet.chunk()); }
    void operator()(const packets::VWTerrainGonePacket& packet) { land.remove(packet.chunk()); }

    void operator()(const packets::VWCloudWeatherPacket&) { ++skies; }
    void operator()(const auto&) {}
    void operator()(const packets::VWLooseNewsPacket& packet) {
        for (const auto& thing : packet.news().things) {
            loose_things[thing.thing()] = *loose::LooseWire::read(thing);
        }
        for (const auto& holder : packet.news().holders) {
            loose_holders[holder.thing()] = holder.player();
        }
        for (const auto thing : packet.news().gone) {
            loose_things.erase(thing);
        }
    }
    void operator()(const packets::VWLooseMovesPacket& packet) {
        for (const auto& move : packet.moves()) {
            if (const auto view = loose::LooseMoveWire::read(move, packet.origin())) {
                loose_things[move.thing()] = *view;
            }
        }
    }
    void operator()(const packets::VWTravelAnswerPacket& packet) { travel = packet.result(); }
    void operator()(const packets::VWLandAnswerPacket& packet) {
        if (packet.refusal()) { last_refusal = *packet.refusal(); }
        else if (packet.made() != 0) { last_made = packet.made(); }
    }
    void operator()(const packets::VWScriptStatePacket& packet) { script_state = packet; }
    void operator()(const packets::VWThingAnimPacket& packet) { thing_anim = packet; }

    PlayerId player{};
    std::map<PlayerId, std::string> names;
    std::map<PlayerId, CompanionRole> companions;
    std::map<PlayerId, wire::AvatarState> avatars;
    TerrainMap land;
    int skies = 0;
    std::optional<packets::TravelResult> travel;
    std::optional<std::uint32_t> needed_version;
    /// What the server told about loose things, as an app would keep it.
    std::map<std::uint32_t, physics::BodyView> loose_things;
    std::map<std::uint32_t, std::uint64_t> loose_holders;
    std::uint64_t last_made = 0;
    std::optional<land::Refusal> last_refusal;
    std::optional<packets::VWScriptStatePacket> script_state;
    std::optional<packets::VWThingAnimPacket> thing_anim;

private:
    net::LoopbackTransport transport_;
};

}  // namespace vw::server
