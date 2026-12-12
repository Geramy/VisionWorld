#pragma once

#include <VWSchemas/movement/Avatars_generated.h>
#include <VWShared/Packets/Core/FrameLimits.hpp>
#include <VWShared/Packets/Core/IVWUdpPacket.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::packets {

/// Some of the avatars near one player. A tick may take several packets, one of
/// which has the player's own avatar: a headset compares it with what it sent to
/// learn when the server refused a move.
///
/// Avatars that are left out have not gone away. Whoever is in view is sent at
/// least every kMaxTicksBetweenUpdates, so a headset drops those it has not heard
/// about for kForgetAfterTicks, which takes several lost datagrams in a row.
class VWAvatarsPacket : public IVWUdpPacket<VWAvatarsPacket> {
public:
    static constexpr PacketId kId = PacketId::Avatars;
    static constexpr std::size_t kMaxAvatars =
        (kMaxUnreliableFrameBytes - 1 - sizeof(wire::AvatarsHeader)) / sizeof(wire::AvatarState);

    static constexpr std::uint32_t kMaxTicksBetweenUpdates = 20;
    static constexpr std::uint32_t kForgetAfterTicks = 60;
    /// The server shows one player no more others than this, and leaves out the
    /// furthest. While those change places, a headset briefly knows more.
    static constexpr std::size_t kMaxInView = 256;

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
