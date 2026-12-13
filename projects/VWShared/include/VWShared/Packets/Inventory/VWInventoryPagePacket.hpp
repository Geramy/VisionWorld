#pragma once

#include <VWShared/Inventory/InventoryPage.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstddef>
#include <utility>

namespace vw::packets {

/// A part of what the player looks at in their inventory, or what changed about it.
class VWInventoryPagePacket : public IVWTcpPacket<VWInventoryPagePacket> {
public:
    static constexpr PacketId kId = PacketId::InventoryPage;
    /// With the longest names these still fit in one frame.
    static constexpr std::size_t kMaxPut = 150;
    static constexpr std::size_t kMaxGone = 1'000;
    static constexpr std::size_t kMaxSteps = 32;

    /// Hold the limits, as a frame that is too long never arrives.
    explicit VWInventoryPagePacket(inventory::InventoryPage page) : page_(std::move(page)) {}

    [[nodiscard]] const inventory::InventoryPage& page() const { return page_; }

private:
    friend class IVWPacket<VWInventoryPagePacket>;

    [[nodiscard]] static std::optional<VWInventoryPagePacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    inventory::InventoryPage page_;
};

}  // namespace vw::packets
