#pragma once

#include <VWSchemas/common/Space_generated.h>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>

namespace vw::packets {

/// The server's answer to VWHelloPacket: the player is in, and starts here.
class VWWelcomePacket : public IVWTcpPacket<VWWelcomePacket> {
public:
    static constexpr PacketId kId = PacketId::Welcome;

    VWWelcomePacket(PlayerId player, std::uint16_t tick_rate_hz, const wire::WorldPosition& spawn)
        : player_(player), tick_rate_hz_(tick_rate_hz), spawn_(spawn) {}

    [[nodiscard]] PlayerId player() const { return player_; }
    [[nodiscard]] std::uint16_t tick_rate_hz() const { return tick_rate_hz_; }
    [[nodiscard]] const wire::WorldPosition& spawn() const { return spawn_; }

private:
    friend class IVWPacket<VWWelcomePacket>;

    [[nodiscard]] static std::optional<VWWelcomePacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    PlayerId player_;
    std::uint16_t tick_rate_hz_;
    wire::WorldPosition spawn_;
};

}  // namespace vw::packets
