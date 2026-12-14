#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>
#include <VWShared/Packets/Core/PacketSets.hpp>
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
    void operator()(const packets::VWTravelAnswerPacket& packet) { travel = packet.result(); }

    PlayerId player{};
    std::map<PlayerId, std::string> names;
    std::map<PlayerId, CompanionRole> companions;
    std::map<PlayerId, wire::AvatarState> avatars;
    TerrainMap land;
    int skies = 0;
    std::optional<packets::TravelResult> travel;
    std::optional<std::uint32_t> needed_version;

private:
    net::LoopbackTransport transport_;
};

}  // namespace vw::server
