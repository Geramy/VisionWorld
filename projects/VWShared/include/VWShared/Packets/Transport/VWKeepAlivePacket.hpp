#pragma once

#include <VWShared/Packets/Core/IVWUdpPacket.hpp>

namespace vw::packets {

/// Shows that the sender is there and that datagrams get through. A client sends
/// it, and the server answers with the same. The id says it all, so the payload
/// is empty.
class VWKeepAlivePacket : public IVWUdpPacket<VWKeepAlivePacket> {
public:
    static constexpr PacketId kId = PacketId::KeepAlive;

    VWKeepAlivePacket() = default;

private:
    friend class IVWPacket<VWKeepAlivePacket>;

    [[nodiscard]] static std::optional<VWKeepAlivePacket> do_parse(ByteView payload) {
        return payload.empty() ? std::make_optional<VWKeepAlivePacket>() : std::nullopt;
    }
    void do_write(ByteBuffer&) const {}
};

}  // namespace vw::packets
