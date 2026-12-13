#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Core/DeviceKey.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Core/PersonProof.hpp>
#include <VWShared/Packets/Core/Channel.hpp>
#include <VWShared/Packets/Core/FrameLimits.hpp>
#include <VWShared/Packets/Core/IVWPacket.hpp>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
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
///   std::optional<PersonProof> do_own_proof();
///   bool do_vouches_for(PeerId peer, const PersonProof& proof);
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

    /// The peers that connected since the last call, whether or not they said anything.
    [[nodiscard]] std::vector<PeerId> take_arrived() { return self().do_take_arrived(); }

    /// The peers found to be gone since the last call, whether they closed the
    /// connection or fell silent. Nothing more will come from them.
    [[nodiscard]] std::vector<PeerId> take_departed() { return self().do_take_departed(); }

protected:
    ITransport() = default;
    ~ITransport() = default;

private:
    [[nodiscard]] Derived& self() { return static_cast<Derived&>(*this); }

    std::uint64_t received_bytes_ = 0;
};

}  // namespace vw::net
