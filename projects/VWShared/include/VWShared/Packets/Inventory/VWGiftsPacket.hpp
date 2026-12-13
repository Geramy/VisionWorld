#pragma once

#include <VWShared/Inventory/ShownGift.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstddef>
#include <utility>
#include <vector>

namespace vw::packets {

/// All that others gave the player and that waits for a yes or no. Sent whenever it changes.
class VWGiftsPacket : public IVWTcpPacket<VWGiftsPacket> {
public:
    static constexpr PacketId kId = PacketId::Gifts;
    static constexpr std::size_t kMaxGifts = 100;

    explicit VWGiftsPacket(std::vector<inventory::ShownGift> gifts) : gifts_(std::move(gifts)) {}

    [[nodiscard]] const std::vector<inventory::ShownGift>& gifts() const { return gifts_; }

private:
    friend class IVWPacket<VWGiftsPacket>;

    [[nodiscard]] static std::optional<VWGiftsPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::vector<inventory::ShownGift> gifts_;
};

}  // namespace vw::packets
