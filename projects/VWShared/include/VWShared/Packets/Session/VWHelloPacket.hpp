#pragma once

#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstddef>
#include <cstdint>
#include <string>

namespace vw::packets {

/// The first packet from a headset. It does not say who the player is: the
/// transport has already proved that.
class VWHelloPacket : public IVWTcpPacket<VWHelloPacket> {
public:
    static constexpr PacketId kId = PacketId::Hello;
    static constexpr std::size_t kMaxNameBytes = 64;

    VWHelloPacket(std::uint32_t protocol_version, std::string display_name);

    [[nodiscard]] std::uint32_t protocol_version() const { return protocol_version_; }
    [[nodiscard]] const std::string& display_name() const { return display_name_; }

private:
    friend class IVWPacket<VWHelloPacket>;

    [[nodiscard]] static std::optional<VWHelloPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t protocol_version_;
    std::string display_name_;
};

}  // namespace vw::packets
