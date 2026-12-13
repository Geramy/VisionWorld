#pragma once

#include <VWSchemas/objects/LooseHand_generated.h>
#include <VWShared/Packets/Core/IVWUdpPacket.hpp>

#include <vector>

namespace vw::packets {

/// Where the sender wants what they hold, for one hand or both.
class VWLooseHandsPacket : public IVWUdpPacket<VWLooseHandsPacket> {
public:
    static constexpr PacketId kId = PacketId::LooseHands;
    static constexpr std::size_t kMaxHands = 2;

    /// Hands beyond kMaxHands are left out.
    explicit VWLooseHandsPacket(std::vector<wire::LooseHand> hands);

    [[nodiscard]] const std::vector<wire::LooseHand>& hands() const { return hands_; }

private:
    friend class IVWPacket<VWLooseHandsPacket>;

    [[nodiscard]] static std::optional<VWLooseHandsPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::vector<wire::LooseHand> hands_;
};

}  // namespace vw::packets
