#pragma once

#include <VWSchemas/movement/Avatars_generated.h>
#include <VWShared/Packets/Core/FrameLimits.hpp>
#include <VWShared/Packets/Core/IVWUdpPacket.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::packets {

/// The avatars near one player, that player included. A headset compares its own
/// entry with what it sent to learn when the server refused a move.
class VWAvatarsPacket : public IVWUdpPacket<VWAvatarsPacket> {
public:
    static constexpr PacketId kId = PacketId::Avatars;
    static constexpr std::size_t kMaxAvatars =
        (kMaxUnreliableFrameBytes - 1 - sizeof(wire::AvatarsHeader)) / sizeof(wire::AvatarState);

    /// `avatars` beyond kMaxAvatars are left out, so put the important ones first.
    VWAvatarsPacket(std::uint32_t server_tick, std::vector<wire::AvatarState> avatars);

    [[nodiscard]] std::uint32_t server_tick() const { return server_tick_; }
    [[nodiscard]] const std::vector<wire::AvatarState>& avatars() const { return avatars_; }

private:
    friend class IVWPacket<VWAvatarsPacket>;

    [[nodiscard]] static std::optional<VWAvatarsPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t server_tick_;
    std::vector<wire::AvatarState> avatars_;
};

}  // namespace vw::packets
