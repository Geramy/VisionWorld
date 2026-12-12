#include <VWShared/Packets/Chat/VWChatMessagePacket.hpp>

#include <VWSchemas/chat/ChatMessage_generated.h>
#include <VWShared/Chat/MessageText.hpp>
#include <VWShared/Packets/Chat/AudienceWire.hpp>
#include <VWShared/Packets/Core/TablePayload.hpp>

namespace vw::packets {

std::optional<VWChatMessagePacket> VWChatMessagePacket::do_parse(ByteView payload) {
    const auto parsed = TablePayload<wire::ChatMessage>::parse(payload);
    if (!parsed) {
        return std::nullopt;
    }
    const auto& row = parsed->table();
    const auto audience = AudienceWire::read(row);
    if (!audience || !chat::MessageText::is_valid(row.text()->string_view())) {
        return std::nullopt;
    }
    return VWChatMessagePacket{{.id = MessageId{row.id()},
                                .audience = *audience,
                                .from = PersonId{row.from()},
                                .name = row.name()->str(),
                                .sent_at_ms = row.sent_at_ms(),
                                .text = row.text()->str()}};
}

void VWChatMessagePacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto [kind, audience] = AudienceWire::write(builder, message_.audience);
    const auto name = builder.CreateString(message_.name);
    const auto text = builder.CreateString(message_.text);
    TablePayload<wire::ChatMessage>::append(
        builder,
        wire::CreateChatMessage(builder, static_cast<std::uint64_t>(message_.id), kind, audience,
                                static_cast<std::uint64_t>(message_.from), name,
                                message_.sent_at_ms, text),
        out);
}

}  // namespace vw::packets
