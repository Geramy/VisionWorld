#include <VWShared/Packets/Chat/VWChatLostPacket.hpp>

#include <VWSchemas/chat/ChatLost_generated.h>
#include <VWShared/Packets/Chat/AudienceWire.hpp>
#include <VWShared/Packets/Core/TablePayload.hpp>

namespace vw::packets {

std::optional<VWChatLostPacket> VWChatLostPacket::do_parse(ByteView payload) {
    const auto parsed = TablePayload<wire::ChatLost>::parse(payload);
    const auto audience = parsed ? AudienceWire::read(parsed->table()) : std::nullopt;
    return audience ? std::optional{VWChatLostPacket{MessageId{parsed->table().message()},
                                                     *audience, parsed->table().sent_at_ms()}}
                    : std::nullopt;
}

void VWChatLostPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto [kind, audience] = AudienceWire::write(builder, audience_);
    TablePayload<wire::ChatLost>::append(
        builder,
        wire::CreateChatLost(builder, static_cast<std::uint64_t>(message_), kind, audience,
                             sent_at_ms_),
        out);
}

}  // namespace vw::packets
