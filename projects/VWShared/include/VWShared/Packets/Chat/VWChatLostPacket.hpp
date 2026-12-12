#pragma once

#include <VWShared/Chat/Audience.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>

namespace vw::packets {

/// A message of this player to a friend waited too long and was never read.
class VWChatLostPacket : public IVWTcpPacket<VWChatLostPacket> {
public:
    static constexpr PacketId kId = PacketId::ChatLost;

    VWChatLostPacket(MessageId message, const chat::Audience& audience, std::int64_t sent_at_ms)
        : message_(message), audience_(audience), sent_at_ms_(sent_at_ms) {}

    [[nodiscard]] MessageId message() const { return message_; }
    [[nodiscard]] const chat::Audience& audience() const { return audience_; }
    /// Milliseconds since 1970.
    [[nodiscard]] std::int64_t sent_at_ms() const { return sent_at_ms_; }

private:
    friend class IVWPacket<VWChatLostPacket>;

    [[nodiscard]] static std::optional<VWChatLostPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    MessageId message_;
    chat::Audience audience_;
    std::int64_t sent_at_ms_;
};

}  // namespace vw::packets
