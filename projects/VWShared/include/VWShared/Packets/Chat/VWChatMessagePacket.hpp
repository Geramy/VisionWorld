#pragma once

#include <VWShared/Chat/Message.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <utility>

namespace vw::packets {

/// Someone wrote something that this player may read.
class VWChatMessagePacket : public IVWTcpPacket<VWChatMessagePacket> {
public:
    static constexpr PacketId kId = PacketId::ChatMessage;

    explicit VWChatMessagePacket(chat::Message message) : message_(std::move(message)) {}

    [[nodiscard]] const chat::Message& message() const { return message_; }

private:
    friend class IVWPacket<VWChatMessagePacket>;

    [[nodiscard]] static std::optional<VWChatMessagePacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    chat::Message message_;
};

}  // namespace vw::packets
