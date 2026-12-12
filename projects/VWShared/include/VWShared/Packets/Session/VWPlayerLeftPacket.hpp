#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

namespace vw::packets {

class VWPlayerLeftPacket : public IVWTcpPacket<VWPlayerLeftPacket> {
public:
    static constexpr PacketId kId = PacketId::PlayerLeft;

    explicit VWPlayerLeftPacket(PlayerId player) : player_(player) {}

    [[nodiscard]] PlayerId player() const { return player_; }

private:
    friend class IVWPacket<VWPlayerLeftPacket>;

    [[nodiscard]] static std::optional<VWPlayerLeftPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    PlayerId player_;
};

}  // namespace vw::packets
