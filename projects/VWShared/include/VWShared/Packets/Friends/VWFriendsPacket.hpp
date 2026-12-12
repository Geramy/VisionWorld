#pragma once

#include <VWShared/Friends/OwnFriends.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstddef>
#include <utility>

namespace vw::packets {

/// The player's friends, who asked whom, and whom the player blocked. It comes when they
/// enter, and again in full whenever that changes.
class VWFriendsPacket : public IVWTcpPacket<VWFriendsPacket> {
public:
    static constexpr PacketId kId = PacketId::Friends;
    /// Together they fit one frame, however long the names are.
    static constexpr std::size_t kMaxFriends = 320;
    static constexpr std::size_t kMaxBlocked = 200;

    /// Those beyond the limits are left out.
    explicit VWFriendsPacket(land::OwnFriends all);

    [[nodiscard]] const land::OwnFriends& all() const { return all_; }

private:
    friend class IVWPacket<VWFriendsPacket>;

    [[nodiscard]] static std::optional<VWFriendsPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    land::OwnFriends all_;
};

}  // namespace vw::packets
