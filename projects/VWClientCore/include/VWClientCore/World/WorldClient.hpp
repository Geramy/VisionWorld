#pragma once

#include <VWClientCore/World/OtherPlayers.hpp>
#include <VWClientCore/World/OwnMovement.hpp>
#include <VWShared/Core/Protocol.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Core/PacketSets.hpp>
#include <VWShared/Terrain/TerrainMap.hpp>

#include <algorithm>
#include <concepts>
#include <cstdint>
#include <optional>
#include <string>

namespace vw::client {

/// One player's side of the conversation with the server. It knows nothing of
/// screens, so the headset app and the test bots use the same one.
template <typename Transport>
    requires std::derived_from<Transport, net::ITransport<Transport>>
class WorldClient {
public:
    WorldClient(Transport& transport, PeerId server) : transport_(transport), server_(server) {}

    void join(const std::string& display_name) {
        transport_.send(server_, packets::VWHelloPacket{kProtocolVersion, display_name});
    }

    void leave() { transport_.send(server_, packets::VWLeavePacket{}); }

    /// Takes in what the server sent since the last call.
    void receive() {
        transport_.poll([&](PeerId from, packets::Channel channel, ByteView frame) {
            if (from == server_) {
                packets::ClientDispatcher::dispatch(channel, frame,
                                                    [&](const auto& packet) { handle(packet); });
            }
        });
    }

    /// Does nothing before the server has let the player in. Without a `yaw` the
    /// player faces the way they go.
    void move_by(const wire::Vec3& offset, float seconds, std::uint32_t client_time_ms,
                 std::optional<float> yaw = std::nullopt) {
        if (own_) {
            transport_.send(server_, packets::VWMovePacket{
                                         own_->move_by(offset, seconds, client_time_ms, yaw)});
        }
    }

    [[nodiscard]] bool is_joined() const { return own_.has_value(); }
    [[nodiscard]] PlayerId player() const { return player_; }
    [[nodiscard]] std::uint16_t tick_rate_hz() const { return tick_rate_hz_; }
    /// Empty before the player has joined.
    [[nodiscard]] const std::optional<OwnMovement>& own() const { return own_; }
    [[nodiscard]] const OtherPlayers& others() const { return others_; }

    /// The land around the player, as far as it has arrived.
    [[nodiscard]] const TerrainMap& land() const { return land_; }
    /// Grows with every change to land().
    [[nodiscard]] std::uint64_t land_change_count() const { return land_change_count_; }
    /// Chunks sent again although nothing about them had changed.
    [[nodiscard]] std::uint32_t repeated_land_count() const { return repeated_land_count_; }

    /// The server's time of the newest picture of the world.
    [[nodiscard]] std::uint32_t newest_tick() const { return newest_tick_; }
    /// Ticks of the world heard about, and how often the server moved the player back.
    [[nodiscard]] std::uint64_t update_count() const { return update_count_; }
    [[nodiscard]] std::uint32_t correction_count() const { return correction_count_; }

private:
    void handle(const packets::VWWelcomePacket& welcome) {
        player_ = welcome.player();
        tick_rate_hz_ = welcome.tick_rate_hz();
        own_.emplace(welcome.spawn());
    }

    void handle(const packets::VWPlayerJoinedPacket& packet) {
        others_.joined(packet.player(), packet.display_name());
    }

    void handle(const packets::VWPlayerLeftPacket& packet) { others_.left(packet.player()); }

    void handle(const packets::VWTerrainChunkPacket& packet) {
        const auto known = land_.find(packet.chunk()->id());
        if (known && known->version() == packet.chunk()->version()) {
            ++repeated_land_count_;
        }
        land_.put(packet.chunk());
        ++land_change_count_;
    }

    void handle(const packets::VWTerrainGonePacket& packet) {
        land_.remove(packet.chunk());
        ++land_change_count_;
    }

    void handle(const packets::VWAvatarsPacket& packet) {
        // The difference stays correct when the counter wraps around.
        const auto age = static_cast<std::int32_t>(newest_tick_ - packet.server_tick());
        const auto is_first = update_count_ == 0;
        constexpr auto kTooOld = packets::VWAvatarsPacket::kForgetAfterTicks;
        if (!own_ || (!is_first && age >= static_cast<std::int32_t>(kTooOld))) {
            return;
        }
        if (is_first || age < 0) {
            newest_tick_ = packet.server_tick();
            ++update_count_;
            others_.advance_to(newest_tick_, tick_rate_hz_);
        }

        const auto& avatars = packet.avatars();
        others_.heard_of(avatars, player_, packet.server_tick());
        const auto self = std::ranges::find(avatars, static_cast<std::uint64_t>(player_),
                                            &wire::AvatarState::player_id);
        const auto is_newest = packet.server_tick() == newest_tick_;
        if (is_newest && self != avatars.end() && own_->reconcile(*self)) {
            ++correction_count_;
        }
    }

    Transport& transport_;
    PeerId server_;
    PlayerId player_{};
    std::uint16_t tick_rate_hz_ = 0;
    std::optional<OwnMovement> own_;
    OtherPlayers others_;
    TerrainMap land_;
    std::uint64_t land_change_count_ = 0;
    std::uint32_t repeated_land_count_ = 0;
    std::uint32_t newest_tick_ = 0;
    std::uint64_t update_count_ = 0;
    std::uint32_t correction_count_ = 0;
};

}  // namespace vw::client
