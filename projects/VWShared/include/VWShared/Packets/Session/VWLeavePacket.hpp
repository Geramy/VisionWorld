#pragma once

#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

namespace vw::packets {

/// A headset leaving on purpose. The id says it all, so the payload is empty.
class VWLeavePacket : public IVWTcpPacket<VWLeavePacket> {
public:
    static constexpr PacketId kId = PacketId::Leave;

    VWLeavePacket() = default;

private:
    friend class IVWPacket<VWLeavePacket>;

    [[nodiscard]] static std::optional<VWLeavePacket> do_parse(ByteView payload) {
        return payload.empty() ? std::make_optional<VWLeavePacket>() : std::nullopt;
    }
    void do_write(ByteBuffer&) const {}
};

}  // namespace vw::packets
