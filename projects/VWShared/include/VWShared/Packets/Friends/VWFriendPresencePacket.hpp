#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Friends/FriendPresence.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <utility>

namespace vw::packets {

/// A friend came, left, went to another city or changed what they show.
class VWFriendPresencePacket : public IVWTcpPacket<VWFriendPresencePacket> {
public:
    static constexpr PacketId kId = PacketId::FriendPresence;

    VWFriendPresencePacket(PersonId person, land::FriendPresence presence)
        : person_(person), presence_(std::move(presence)) {}

    [[nodiscard]] PersonId person() const { return person_; }
    [[nodiscard]] const land::FriendPresence& presence() const { return presence_; }

private:
    friend class IVWPacket<VWFriendPresencePacket>;

    [[nodiscard]] static std::optional<VWFriendPresencePacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    PersonId person_;
    land::FriendPresence presence_;
};

}  // namespace vw::packets
