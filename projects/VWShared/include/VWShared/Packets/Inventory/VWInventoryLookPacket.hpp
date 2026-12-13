#pragma once

#include <VWShared/Inventory/InventoryLook.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstddef>
#include <cstdint>
#include <utility>

namespace vw::packets {

/// A player opens a folder, searches or looks away. From then on the server sends this and
/// no more, in VWInventoryPagePackets.
class VWInventoryLookPacket : public IVWTcpPacket<VWInventoryLookPacket> {
public:
    static constexpr PacketId kId = PacketId::InventoryLook;
    static constexpr std::size_t kMaxSearchBytes = 64;

    VWInventoryLookPacket(std::uint32_t request, inventory::InventoryLook what)
        : request_(request), what_(std::move(what)) {}

    /// Comes back with every page. The looks have a count of their own.
    [[nodiscard]] std::uint32_t request() const { return request_; }
    [[nodiscard]] const inventory::InventoryLook& what() const { return what_; }

private:
    friend class IVWPacket<VWInventoryLookPacket>;

    [[nodiscard]] static std::optional<VWInventoryLookPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t request_;
    inventory::InventoryLook what_;
};

}  // namespace vw::packets
