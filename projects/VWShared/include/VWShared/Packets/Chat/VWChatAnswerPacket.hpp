#pragma once

#include <VWShared/Chat/Refusal.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>
#include <optional>

namespace vw::packets {

/// What became of a message. It does not say who received it, or whether anybody did.
class VWChatAnswerPacket : public IVWTcpPacket<VWChatAnswerPacket> {
public:
    static constexpr PacketId kId = PacketId::ChatAnswer;

    [[nodiscard]] static VWChatAnswerPacket sent(std::uint32_t request, MessageId message,
                                                 std::int64_t at_ms) {
        return {request, message, at_ms, std::nullopt};
    }
    [[nodiscard]] static VWChatAnswerPacket refused(std::uint32_t request, chat::Refusal why) {
        return {request, MessageId{}, 0, why};
    }

    [[nodiscard]] std::uint32_t request() const { return request_; }
    /// Empty when it was sent.
    [[nodiscard]] const std::optional<chat::Refusal>& refusal() const { return refusal_; }
    /// What identifies it from now on. No id when it was refused.
    [[nodiscard]] MessageId message() const { return message_; }
    /// Milliseconds since 1970, by the server's clock.
    [[nodiscard]] std::int64_t sent_at_ms() const { return sent_at_ms_; }

private:
    friend class IVWPacket<VWChatAnswerPacket>;

    VWChatAnswerPacket(std::uint32_t request, MessageId message, std::int64_t sent_at_ms,
                       std::optional<chat::Refusal> refusal)
        : request_(request), message_(message), sent_at_ms_(sent_at_ms), refusal_(refusal) {}

    [[nodiscard]] static std::optional<VWChatAnswerPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t request_;
    MessageId message_;
    std::int64_t sent_at_ms_;
    std::optional<chat::Refusal> refusal_;
};

}  // namespace vw::packets
