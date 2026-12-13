#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Core/DeviceKey.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Core/PersonProof.hpp>
#include <VWShared/Neighbours/Acquaintance.hpp>
#include <VWShared/Packets/Core/Channel.hpp>
#include <VWShared/Packets/Core/FrameLimits.hpp>
#include <VWShared/Packets/Core/IVWPacket.hpp>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace vw::net {

/// CRTP base of everything that carries frames between a headset and a server.
/// Derived provides:
///   bool do_send(PeerId to, packets::Channel channel, ByteBuffer frame);
///   std::size_t do_poll(handler);
///   std::vector<PeerId> do_take_arrived();
///   std::vector<PeerId> do_take_departed();
///   std::size_t do_unsent_bytes(PeerId to);
///   void do_drop(PeerId peer);
///   std::string do_origin_of(PeerId peer);
///   bool do_keeps_private(PeerId peer);
///   std::optional<DeviceKey> do_device_of(PeerId peer);
/// and, when its network proves who wears a device:
///   std::optional<PersonProof> do_own_proof();
///   bool do_vouches_for(PeerId peer, const PersonProof& proof);
/// and, when it can join the devices of two players directly:
///   bool do_introduce(PeerId to, std::span<const Acquaintance> others);
///   bool do_send_straight(PlayerId to, ByteView frame);
///   void do_poll_straight(handler);
template <typename Derived>
class ITransport {
public:
    /// False when the frame is too large or the peer is gone. True means queued,
    /// not delivered.
    template <packets::PacketType Packet>
    bool send(PeerId to, const Packet& packet) {
        constexpr auto limit = Packet::kChannel == packets::Channel::Unreliable
                                   ? packets::kMaxUnreliableFrameBytes
                                   : packets::kMaxReliableFrameBytes;
        auto frame = packet.to_frame();
        return frame.size() <= limit && self().do_send(to, Packet::kChannel, std::move(frame));
    }

    /// Calls `handler(from, channel, frame)` for each frame received since the
    /// last call, and returns how many there were. The frame is valid only
    /// during the call.
    template <std::invocable<PeerId, packets::Channel, ByteView> Handler>
    std::size_t poll(Handler&& handler) {
        auto counted = [&](PeerId from, packets::Channel channel, ByteView frame) {
            received_bytes_ += frame.size();
            handler(from, channel, frame);
        };
        return self().do_poll(counted);
    }

    /// The size of every frame received so far, without what carries them.
    [[nodiscard]] std::uint64_t received_bytes() const { return received_bytes_; }

    /// How much of what was sent reliably still waits here, because the peer takes
    /// it slowly. A peer that lets too much wait is dropped.
    [[nodiscard]] std::size_t unsent_bytes(PeerId to) { return self().do_unsent_bytes(to); }

    /// Ends the connection to a peer. Nothing more comes from it, not even what it had
    /// already sent.
    void drop(PeerId peer) { self().do_drop(peer); }

    /// The address of the machine a peer is on, the same however often it connects. Empty
    /// when that is unknown.
    [[nodiscard]] std::string origin_of(PeerId peer) { return self().do_origin_of(peer); }

    /// False when somebody on the way to the peer could listen: the connection is neither
    /// encrypted nor within one home.
    [[nodiscard]] bool keeps_private(PeerId peer) { return self().do_keeps_private(peer); }

    /// The device a peer is on, as the network has proven it and not as the peer says.
    /// The same for as long as the peer is connected. Empty without such a network.
    [[nodiscard]] std::optional<DeviceKey> device_of(PeerId peer) {
        return self().do_device_of(peer);
    }

    /// For a client: shows the server who wears this headset. Good for this connection
    /// only. Empty when nobody said who, or without a network that proves devices.
    [[nodiscard]] std::optional<PersonProof> own_proof() { return self().do_own_proof(); }

    /// True when the peer is on a device of the person that `proof` names, who agreed to
    /// this very connection. Takes a while to check.
    [[nodiscard]] bool vouches_for(PeerId peer, const PersonProof& proof) {
        return self().do_vouches_for(peer, proof);
    }

    /// For a server: lets the device of a client exchange packets directly with those of
    /// `others`, and with no one else from now on. It works once both sides were told, and
    /// ends by itself after Acquaintance::kLasts. False when the network does not know all
    /// of them yet, as with somebody who has just come: then say it again soon.
    [[nodiscard]] bool introduce(PeerId to, std::span<const Acquaintance> others) {
        return self().do_introduce(to, others);
    }

    /// For a client: sends an unreliable frame straight to the device of another player.
    /// False when no direct way there is known to work at this moment.
    [[nodiscard]] bool send_straight(PlayerId to, ByteView frame) {
        return self().do_send_straight(to, frame);
    }
    /// Calls `handler(from, frame)` for each frame that has come this way. The network
    /// vouches for who sent it, but it may be anything. Valid only during the call.
    template <std::invocable<PlayerId, ByteView> Handler>
    void poll_straight(Handler&& handler) {
        self().do_poll_straight(handler);
    }

    /// The peers that connected since the last call, whether or not they said anything.
    [[nodiscard]] std::vector<PeerId> take_arrived() { return self().do_take_arrived(); }

    /// The peers found to be gone since the last call, whether they closed the
    /// connection or fell silent. Nothing more will come from them.
    [[nodiscard]] std::vector<PeerId> take_departed() { return self().do_take_departed(); }

protected:
    ITransport() = default;
    ~ITransport() = default;

    /// Of a network that proves nothing, and only joins clients with their server.
    [[nodiscard]] static std::optional<PersonProof> do_own_proof() { return std::nullopt; }
    [[nodiscard]] static bool do_vouches_for(PeerId, const PersonProof&) { return false; }
    [[nodiscard]] static bool do_introduce(PeerId, std::span<const Acquaintance>) { return true; }
    [[nodiscard]] static bool do_send_straight(PlayerId, ByteView) { return false; }
    static void do_poll_straight(const auto&) {}

private:
    [[nodiscard]] Derived& self() { return static_cast<Derived&>(*this); }

    std::uint64_t received_bytes_ = 0;
};

}  // namespace vw::net
