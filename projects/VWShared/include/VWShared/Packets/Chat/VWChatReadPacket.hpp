#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

namespace vw::packets {

/// The player has read a message to them or their group, or a notice that theirs was lost.
/// Until the server hears this it brings the same again on every visit. It tells nobody.
class VWChatReadPacket : public IVWTcpPacket<VWChatReadPacket> {
public:
    static constexpr PacketId kId = PacketId::ChatRead;

    explicit VWChatReadPacket(MessageId message) : message_(message) {}

    [[nodiscard]] MessageId message() const { return message_; }

private:
    friend class IVWPacket<VWChatReadPacket>;

    [[nodiscard]] static std::optional<VWChatReadPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    MessageId message_;
};

}  // namespace vw::packets
