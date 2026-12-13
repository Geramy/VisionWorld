#pragma once

#include <VWShared/Inventory/InventoryRequest.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstddef>
#include <cstdint>
#include <utility>

namespace vw::packets {

/// A player wants to do something with their things. The server answers every request with
/// one VWLandAnswerPacket, after the change is stored.
class VWInventoryRequestPacket : public IVWTcpPacket<VWInventoryRequestPacket> {
public:
    static constexpr PacketId kId = PacketId::InventoryRequest;
    static constexpr std::size_t kMaxEntries = 500;

    /// Whether the other end reads it at all. Whether it is right is judged there.
    [[nodiscard]] static bool can_carry(const inventory::InventoryRequest& deed);

    VWInventoryRequestPacket(std::uint32_t request, inventory::InventoryRequest deed)
        : request_(request), deed_(std::move(deed)) {}

    /// Comes back in the answer. All requests of a player share one count.
    [[nodiscard]] std::uint32_t request() const { return request_; }
    [[nodiscard]] const inventory::InventoryRequest& deed() const { return deed_; }

private:
    friend class IVWPacket<VWInventoryRequestPacket>;

    [[nodiscard]] static std::optional<VWInventoryRequestPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t request_;
    inventory::InventoryRequest deed_;
};

}  // namespace vw::packets
