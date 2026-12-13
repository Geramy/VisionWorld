#pragma once

#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>
#include <utility>

namespace vw::packets {

/// What is in the item that a VWInventoryReadPacket asked about.
class VWInventoryContentPacket : public IVWTcpPacket<VWInventoryContentPacket> {
public:
    static constexpr PacketId kId = PacketId::InventoryContent;

    VWInventoryContentPacket(std::uint32_t request, ByteBuffer bytes)
        : request_(request), bytes_(std::move(bytes)) {}

    [[nodiscard]] std::uint32_t request() const { return request_; }
    [[nodiscard]] const ByteBuffer& bytes() const { return bytes_; }

private:
    friend class IVWPacket<VWInventoryContentPacket>;

    [[nodiscard]] static std::optional<VWInventoryContentPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t request_;
    ByteBuffer bytes_;
};

}  // namespace vw::packets
