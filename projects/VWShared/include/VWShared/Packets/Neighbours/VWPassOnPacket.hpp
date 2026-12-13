#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Packets/Core/IVWUdpPacket.hpp>

#include <cstddef>
#include <utility>

namespace vw::packets {

/// What one player says to another, by way of the server, where the network cannot join two
/// devices directly. The server does not listen to it. Everything else has better ways.
class VWPassOnPacket : public IVWUdpPacket<VWPassOnPacket> {
public:
    static constexpr PacketId kId = PacketId::PassOn;
    /// Enough for a voice.
    static constexpr std::size_t kMaxFrameBytes = 512;

    /// `player` is the receiver on the way to the server, and the sender from there on.
    VWPassOnPacket(PlayerId player, ByteBuffer frame)
        : player_(player), frame_(std::move(frame)) {}

    /// Whether a frame for another device may go this way.
    [[nodiscard]] static bool carries(ByteView frame);

    [[nodiscard]] PlayerId player() const { return player_; }
    [[nodiscard]] const ByteBuffer& frame() const { return frame_; }

private:
    friend class IVWPacket<VWPassOnPacket>;

    [[nodiscard]] static std::optional<VWPassOnPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    PlayerId player_;
    ByteBuffer frame_;
};

}  // namespace vw::packets
