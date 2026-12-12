#pragma once

#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>

namespace vw::packets {

/// The server's answer to a VWHelloPacket of another protocol version. This packet must
/// never change, or older apps could not tell people to update them.
class VWVersionRefusedPacket : public IVWTcpPacket<VWVersionRefusedPacket> {
public:
    static constexpr PacketId kId = PacketId::VersionRefused;

    explicit VWVersionRefusedPacket(std::uint32_t server_version)
        : server_version_(server_version) {}

    [[nodiscard]] std::uint32_t server_version() const { return server_version_; }

private:
    friend class IVWPacket<VWVersionRefusedPacket>;

    [[nodiscard]] static std::optional<VWVersionRefusedPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t server_version_;
};

}  // namespace vw::packets
