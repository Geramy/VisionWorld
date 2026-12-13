#pragma once

#include <VWShared/Inventory/EntryId.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>

namespace vw::packets {

/// A player wants to see what is in an item. The answer is a VWInventoryContentPacket, or a
/// VWLandAnswerPacket that says why not.
class VWInventoryReadPacket : public IVWTcpPacket<VWInventoryReadPacket> {
public:
    static constexpr PacketId kId = PacketId::InventoryRead;

    VWInventoryReadPacket(std::uint32_t request, inventory::EntryId item)
        : request_(request), item_(item) {}

    /// Shares one count with all requests of the player.
    [[nodiscard]] std::uint32_t request() const { return request_; }
    [[nodiscard]] inventory::EntryId item() const { return item_; }

private:
    friend class IVWPacket<VWInventoryReadPacket>;

    [[nodiscard]] static std::optional<VWInventoryReadPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t request_;
    inventory::EntryId item_;
};

}  // namespace vw::packets
