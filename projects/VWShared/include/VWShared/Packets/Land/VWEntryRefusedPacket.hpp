#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

namespace vw::packets {

/// The land does not let the player in, or no longer. Until they turn away it comes
/// every few seconds at most, not for each step.
class VWEntryRefusedPacket : public IVWTcpPacket<VWEntryRefusedPacket> {
public:
    static constexpr PacketId kId = PacketId::EntryRefused;

    explicit VWEntryRefusedPacket(AreaId area) : area_(area) {}

    [[nodiscard]] AreaId area() const { return area_; }

private:
    friend class IVWPacket<VWEntryRefusedPacket>;

    [[nodiscard]] static std::optional<VWEntryRefusedPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    AreaId area_;
};

}  // namespace vw::packets
