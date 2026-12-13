#pragma once

#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

namespace vw::packets {

/// The server's last word to a device whose person went on with another one. It must not come
/// back by itself, or the two would take turns for ever. The payload is empty.
class VWOtherDevicePacket : public IVWTcpPacket<VWOtherDevicePacket> {
public:
    static constexpr PacketId kId = PacketId::OtherDevice;

    VWOtherDevicePacket() = default;

private:
    friend class IVWPacket<VWOtherDevicePacket>;

    [[nodiscard]] static std::optional<VWOtherDevicePacket> do_parse(ByteView payload) {
        return payload.empty() ? std::make_optional<VWOtherDevicePacket>() : std::nullopt;
    }
    void do_write(ByteBuffer&) const {}
};

}  // namespace vw::packets
