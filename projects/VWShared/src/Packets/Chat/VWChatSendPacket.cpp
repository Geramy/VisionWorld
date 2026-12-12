#include <VWShared/Packets/Chat/VWChatSendPacket.hpp>

#include <VWSchemas/chat/ChatSend_generated.h>
#include <VWShared/Chat/MessageText.hpp>
#include <VWShared/Packets/Chat/AudienceWire.hpp>
#include <VWShared/Packets/Core/TablePayload.hpp>

namespace vw::packets {

std::optional<VWChatSendPacket> VWChatSendPacket::do_parse(ByteView payload) {
    const auto parsed = TablePayload<wire::ChatSend>::parse(payload);
    if (!parsed) {
        return std::nullopt;
    }
    const auto audience = AudienceWire::read(parsed->table());
    const auto text = parsed->table().text()->string_view();
    if (!audience || !chat::MessageText::is_valid(text)) {
        return std::nullopt;
    }
    return VWChatSendPacket{parsed->table().request(), *audience, std::string{text}};
}

void VWChatSendPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto [kind, audience] = AudienceWire::write(builder, audience_);
    const auto text = builder.CreateString(text_);
    TablePayload<wire::ChatSend>::append(
        builder, wire::CreateChatSend(builder, request_, kind, audience, text), out);
}

}  // namespace vw::packets
