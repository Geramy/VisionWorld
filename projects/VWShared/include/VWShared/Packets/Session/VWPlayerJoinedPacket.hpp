#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <string>

namespace vw::packets {

/// Tells a headset who a player is, before their avatar needs a name.
class VWPlayerJoinedPacket : public IVWTcpPacket<VWPlayerJoinedPacket> {
public:
    static constexpr PacketId kId = PacketId::PlayerJoined;

    VWPlayerJoinedPacket(PlayerId player, std::string display_name, PersonId person = {});

    [[nodiscard]] PlayerId player() const { return player_; }
    [[nodiscard]] const std::string& display_name() const { return display_name_; }
    /// Nobody for a guest.
    [[nodiscard]] PersonId person() const { return person_; }

private:
    friend class IVWPacket<VWPlayerJoinedPacket>;

    [[nodiscard]] static std::optional<VWPlayerJoinedPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    PlayerId player_;
    std::string display_name_;
    PersonId person_;
};

}  // namespace vw::packets
