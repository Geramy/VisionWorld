#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Neighbours/Neighbour.hpp>
#include <VWShared/Packets/Core/Channel.hpp>
#include <VWShared/Packets/Core/FrameLimits.hpp>
#include <VWShared/Packets/Core/IVWPacket.hpp>

#include <algorithm>
#include <concepts>
#include <span>
#include <utility>

namespace vw::net {

/// CRTP base of what carries packets from one player's device straight to another's, past
/// the server. The kind of packet is the channel: voice now, other things later. Only
/// packets that may get lost go this way. Derived provides:
///   void do_link_with(std::span<const Neighbour> neighbours);
///   bool do_send(PlayerId to, ByteBuffer frame);
///   void do_poll(handler);
template <typename Derived>
class IPeerLink {
public:
    /// Says who the neighbours are from now on. All others are cut off at once. A link
    /// works when both sides were told of each other.
    void link_with(std::span<const Neighbour> neighbours) {
        self().do_link_with(neighbours.first(std::min(neighbours.size(), Neighbour::kMost)));
    }

    /// False when the player is no neighbour. True promises nothing.
    template <packets::PacketType Packet>
        requires(Packet::kChannel == packets::Channel::Unreliable)
    bool send(PlayerId to, const Packet& packet) {
        auto frame = packet.to_frame();
        return frame.size() <= packets::kMaxUnreliableFrameBytes &&
               self().do_send(to, std::move(frame));
    }

    /// Calls `handler(from, frame)` for each frame that has come from a neighbour. Nobody
    /// can speak as somebody else, but what they say may be anything. The frame is valid
    /// only during the call.
    template <std::invocable<PlayerId, ByteView> Handler>
    void poll(Handler&& handler) {
        self().do_poll(handler);
    }

protected:
    IPeerLink() = default;
    ~IPeerLink() = default;

private:
    [[nodiscard]] Derived& self() { return static_cast<Derived&>(*this); }
};

}  // namespace vw::net
