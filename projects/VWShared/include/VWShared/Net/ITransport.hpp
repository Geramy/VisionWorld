#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Packets/Core/Channel.hpp>
#include <VWShared/Packets/Core/FrameLimits.hpp>
#include <VWShared/Packets/Core/IVWPacket.hpp>

#include <concepts>
#include <cstddef>
#include <utility>

namespace vw::net {

/// CRTP base of everything that carries frames between a headset and a server.
/// Derived provides:
///   bool do_send(PeerId to, packets::Channel channel, ByteBuffer frame);
///   std::size_t do_poll(handler);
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
        return self().do_poll(handler);
    }

protected:
    ITransport() = default;
    ~ITransport() = default;

private:
    [[nodiscard]] Derived& self() { return static_cast<Derived&>(*this); }
};

}  // namespace vw::net
