#pragma once

#include <VWSchemas/objects/LooseHand_generated.h>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

namespace vw::packets {

/// The sender takes a loose thing or lets it go, which is how things are thrown. The answer is
/// the holder in the next VWLooseNewsPacket.
class VWLooseGripPacket : public IVWTcpPacket<VWLooseGripPacket> {
public:
    static constexpr PacketId kId = PacketId::LooseGrip;

    VWLooseGripPacket(const wire::LooseHand& hand, bool is_taking)
        : hand_(hand), is_taking_(is_taking) {}

    [[nodiscard]] const wire::LooseHand& hand() const { return hand_; }
    [[nodiscard]] bool is_taking() const { return is_taking_; }

private:
    friend class IVWPacket<VWLooseGripPacket>;

    [[nodiscard]] static std::optional<VWLooseGripPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    wire::LooseHand hand_;
    bool is_taking_;
};

}  // namespace vw::packets
