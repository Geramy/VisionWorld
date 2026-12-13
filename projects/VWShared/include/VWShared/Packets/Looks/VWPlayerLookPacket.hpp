#pragma once

#include <VWShared/Avatar/AvatarLook.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <memory>
#include <utility>

namespace vw::packets {

/// Tells a headset how a player looks: after VWPlayerJoinedPacket for someone who has
/// chosen, and whenever that changes. Players with an account also hear it about
/// themselves when they arrive.
class VWPlayerLookPacket : public IVWTcpPacket<VWPlayerLookPacket> {
public:
    using Look = std::shared_ptr<const avatar::AvatarLook>;

    static constexpr PacketId kId = PacketId::PlayerLook;

    VWPlayerLookPacket(PlayerId player, Look look) : player_(player), look_(std::move(look)) {}

    [[nodiscard]] PlayerId player() const { return player_; }
    /// Null for someone who has not chosen.
    [[nodiscard]] const Look& look() const { return look_; }

private:
    friend class IVWPacket<VWPlayerLookPacket>;

    [[nodiscard]] static std::optional<VWPlayerLookPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    PlayerId player_;
    Look look_;
};

}  // namespace vw::packets
