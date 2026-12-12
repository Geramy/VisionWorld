#pragma once

#include <VWShared/Chat/Audience.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>
#include <string>
#include <utility>

namespace vw::packets {

/// A player writes something. The server answers every one with a VWChatAnswerPacket.
class VWChatSendPacket : public IVWTcpPacket<VWChatSendPacket> {
public:
    static constexpr PacketId kId = PacketId::ChatSend;

    /// A packet whose text is no valid MessageText is not read.
    VWChatSendPacket(std::uint32_t request, const chat::Audience& audience, std::string text)
        : request_(request), audience_(audience), text_(std::move(text)) {}

    [[nodiscard]] std::uint32_t request() const { return request_; }
    [[nodiscard]] const chat::Audience& audience() const { return audience_; }
    [[nodiscard]] const std::string& text() const { return text_; }

private:
    friend class IVWPacket<VWChatSendPacket>;

    [[nodiscard]] static std::optional<VWChatSendPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t request_;
    chat::Audience audience_;
    std::string text_;
};

}  // namespace vw::packets
