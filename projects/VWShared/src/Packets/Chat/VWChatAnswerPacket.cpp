#include <VWShared/Packets/Chat/VWChatAnswerPacket.hpp>

#include <VWSchemas/chat/ChatAnswer_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>

namespace vw::packets {

std::optional<VWChatAnswerPacket> VWChatAnswerPacket::do_parse(ByteView payload) {
    const auto parsed = TablePayload<wire::ChatAnswer>::parse(payload);
    if (!parsed) {
        return std::nullopt;
    }
    const auto& answer = parsed->table();
    if (answer.message() != 0) {
        return sent(answer.request(), MessageId{answer.message()}, answer.sent_at_ms());
    }
    if (answer.refusal() > static_cast<std::uint8_t>(chat::Refusal::Busy)) {
        return std::nullopt;
    }
    return refused(answer.request(), chat::Refusal{answer.refusal()});
}

void VWChatAnswerPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto refusal = static_cast<std::uint8_t>(refusal_.value_or(chat::Refusal{}));
    TablePayload<wire::ChatAnswer>::append(
        builder,
        wire::CreateChatAnswer(builder, request_, static_cast<std::uint64_t>(message_),
                               sent_at_ms_, refusal),
        out);
}

}  // namespace vw::packets
