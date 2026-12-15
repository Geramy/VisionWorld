#pragma once

#include <VWClientCore/Land/ReceivedLand.hpp>
#include <VWClientCore/Loose/LooseView.hpp>
#include <VWClientCore/Timing/ServerClock.hpp>
#include <VWClientCore/Weather/ReceivedWeather.hpp>
#include <VWClientCore/World/AwaitedTravel.hpp>
#include <VWClientCore/World/KnownCommunity.hpp>
#include <VWClientCore/World/OtherPlayers.hpp>
#include <VWClientCore/World/OwnMovement.hpp>
#include <VWShared/Core/Protocol.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Core/PacketSets.hpp>

#include <algorithm>
#include <chrono>
#include <concepts>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>

namespace vw::client {

/// One player's side of the conversation with the server. It knows nothing of
/// screens, so the headset app and the test bots use the same one.
template <typename Transport>
    requires std::derived_from<Transport, net::ITransport<Transport>>
class WorldClient {
public:
    WorldClient(Transport& transport, PeerId server) : transport_(transport), server_(server) {}

    void join(const std::string& display_name) {
        if (const auto proof = transport_.own_proof()) {
            transport_.send(server_, packets::VWPersonProofPacket{*proof});
        }
        transport_.send(server_, packets::VWHelloPacket{kProtocolVersion, display_name});
    }

    void leave() { transport_.send(server_, packets::VWLeavePacket{}); }

    /// Takes in what the server sent since the last call. Call it often, as that is how
    /// the client learns the server's time.
    void receive() { receive(&std::chrono::steady_clock::now); }
    /// With another time than that of the system, for tests.
    void receive(TimePoint now) {
        receive([now] { return now; });
    }
    template <std::invocable Clock>
    void receive(const Clock& clock) {
        auto has_read = false;
        transport_.poll([&](PeerId from, packets::Channel channel, ByteView frame) {
            // Not before: the transport has read everything by now, and a pause of the
            // program would make datagrams seem to arrive too early.
            if (!std::exchange(has_read, true)) {
                now_ = clock();
            }
            if (from == server_) {
                packets::ClientDispatcher::dispatch(channel, frame,
                                                    [&](const auto& packet) { handle(packet); });
            }
        });
        // For the moves that follow, as taking all that in may have lasted a while.
        now_ = clock();
    }

    /// Does nothing before the server has let the player in, and while they wait to
    /// travel. Without a `yaw` the player faces the way they go.
    void move_by(const wire::Vec3& offset, float seconds, std::uint32_t client_time_ms,
                 std::optional<float> yaw = std::nullopt,
                 std::optional<JumpArc::Extra> second_jump = std::nullopt) {
        if (own_ && !travel_.is_waiting()) {
            const auto move = own_->move_by(offset, seconds, client_time_ms, yaw);
            if (second_jump) {
                transport_.send(server_, packets::VWSecondJumpMovePacket{move, *second_jump});
            } else {
                transport_.send(server_, packets::VWMovePacket{move});
            }
            clock_.sent_move(move.sequence(), now_);
        }
    }
    /// Tells how the player holds their head and hands.
    void hold(const avatar::TrackedBody& body, std::uint32_t client_time_ms) {
        if (own_) {
            transport_.send(server_, packets::VWPosePacket{client_time_ms, body});
        }
    }

    /// Asks the server to stand at a place, however far, or next to a person. The answer
    /// comes through take_travel_answer(). Until then the player stands still, and
    /// asking again does nothing.
    template <typename Goal>
    void travel_to(const Goal& goal) {
        if (const auto question = own_ ? travel_.ask(goal, own_->sequence()) : std::nullopt) {
            transport_.send(server_, *question);
        }
    }
    [[nodiscard]] bool is_travelling() const { return travel_.is_waiting(); }

    /// The answer, once. After a yes the player already stands at the new place, where
    /// the land may take a few seconds to arrive.
    [[nodiscard]] std::optional<packets::VWTravelAnswerPacket> take_travel_answer() {
        return travel_.take_answer();
    }

    [[nodiscard]] bool is_joined() const { return own_.has_value(); }
    [[nodiscard]] PlayerId player() const { return player_; }
    [[nodiscard]] std::uint16_t tick_rate_hz() const { return tick_rate_hz_; }
    /// Empty before the player has joined.
    [[nodiscard]] const std::optional<OwnMovement>& own() const { return own_; }
    [[nodiscard]] const OtherPlayers& others() const { return others_; }

    /// The land around the player, as far as it has arrived.
    [[nodiscard]] const TerrainMap& land() const { return land_.land(); }
    /// What the server has told of the loose things. See LooseView.
    [[nodiscard]] const LooseView& loose() const { return loose_; }
    /// See ReceivedLand.
    [[nodiscard]] std::uint64_t land_change_count() const { return land_.change_count(); }
    [[nodiscard]] std::uint32_t repeated_land_count() const { return land_.repeated_count(); }

    /// Asks how a piece of the world looks from far above. `known_version` is the one at
    /// hand, or 0. Does nothing while an earlier question waits for its answer.
    void ask_overview(const globe::PieceId& tile, std::uint32_t known_version) {
        if (own_ && !awaits_overview_) {
            awaits_overview_ = true;
            transport_.send(server_, packets::VWLandOverviewRequestPacket{tile, known_version});
        }
    }
    [[nodiscard]] bool awaits_overview() const { return awaits_overview_; }
    /// The answer, once.
    [[nodiscard]] std::optional<packets::VWLandOverviewPacket> take_overview() {
        return std::exchange(overview_, std::nullopt);
    }

    [[nodiscard]] KnownCommunity& known() { return known_; }
    [[nodiscard]] const KnownCommunity& known() const { return known_; }
    [[nodiscard]] const KnownLand& known_land() const { return known_.land; }
    /// Asks for a change, about a place, or says something. Returns the number of the answer.
    std::uint32_t ask(const auto& wish) {
        const auto packet = known_.request_for(wish);
        transport_.send(server_, packet);
        return packet.request();
    }
    void tell(const auto& packet) { transport_.send(server_, packet); }
    [[nodiscard]] std::pair<Transport&, PeerId> way_to_server() { return {transport_, server_}; }
    /// What waits to leave this device.
    [[nodiscard]] std::size_t unsent_bytes() { return transport_.unsent_bytes(server_); }
    [[nodiscard]] bool keeps_private() { return transport_.keeps_private(server_); }

    /// The sky, also after the last receive(). Empty before the server has described it.
    [[nodiscard]] std::optional<CloudWeather> weather_at(TimePoint now) const {
        const auto tick = clock_.tick_at(now);
        return tick ? weather_.at(*tick, tick_rate_hz_) : std::nullopt;
    }

    /// The server's time of the newest picture of the world.
    [[nodiscard]] std::uint32_t newest_tick() const { return newest_tick_; }
    /// Ticks of the world heard about, and how often the server moved the player back.
    [[nodiscard]] std::uint64_t update_count() const { return update_count_; }
    [[nodiscard]] std::uint32_t correction_count() const { return correction_count_; }

private:
    template <typename Packet>
        requires std::invocable<KnownCommunity&, const Packet&>
    void handle(const Packet& packet) {
        known_(packet);
    }

    void handle(const packets::VWWelcomePacket& welcome) {
        player_ = welcome.player();
        tick_rate_hz_ = welcome.tick_rate_hz();
        own_.emplace(welcome.spawn(), welcome.yaw());
        known_(welcome);
    }

    void handle(const packets::VWTravelAnswerPacket& answer) {
        if (travel_.hear(answer)) { own_->put_at(answer.position()); }
    }
    void handle(const packets::VWPlayerJoinedPacket& packet) {
        others_.joined(packet.player(), packet.display_name(), packet.companion());
        known_(packet);
    }
    void handle(const packets::VWPlayerLeftPacket& packet) {
        others_.left(packet.player()); known_(packet);
    }
    void handle(const packets::VWLandOverviewPacket& packet) {
        overview_ = packet; awaits_overview_ = false;
    }
    void handle(const packets::VWCloudWeatherPacket& packet) { weather_.take(packet); }
    void handle(const packets::VWLooseNewsPacket& packet) { loose_.hear(packet); }
    void handle(const packets::VWLooseMovesPacket& packet) { loose_.hear(packet); }
    template <typename Packet>
        requires std::invocable<ReceivedLand&, const Packet&>
    void handle(const Packet& packet) { land_(packet); }
    void handle(const packets::VWPosesPacket& packet) {
        others_.heard_poses(packet.poses(), player_, packet.server_tick());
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
            clock_.heard_tick(newest_tick_, tick_rate_hz_, now_);
        }

        const auto& avatars = packet.avatars();
        others_.heard_of(avatars, player_, packet.server_tick());
        const auto self = std::ranges::find(avatars, static_cast<std::uint64_t>(player_),
                                            &wire::AvatarState::player_id);
        if (packet.server_tick() == newest_tick_ && self != avatars.end()) {
            clock_.heard_move(self->sequence(), newest_tick_, now_);
            correction_count_ += own_->reconcile(*self) ? 1 : 0;
        }
    }

    Transport& transport_;
    PeerId server_;
    PlayerId player_{};
    std::uint16_t tick_rate_hz_ = 0;
    std::optional<OwnMovement> own_;
    AwaitedTravel travel_;
    OtherPlayers others_;
    KnownCommunity known_;
    ReceivedLand land_;
    bool awaits_overview_ = false;
    std::optional<packets::VWLandOverviewPacket> overview_;
    ServerClock clock_;
    ReceivedWeather weather_;
    LooseView loose_;
    TimePoint now_{};
    std::uint32_t newest_tick_ = 0;
    std::uint64_t update_count_ = 0;
    std::uint32_t correction_count_ = 0;
};

}  // namespace vw::client
