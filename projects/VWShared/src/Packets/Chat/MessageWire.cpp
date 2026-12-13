#include <VWShared/Packets/Chat/MessageWire.hpp>

#include <VWShared/Chat/MessageText.hpp>
#include <VWShared/Packets/Chat/AudienceWire.hpp>

namespace vw::packets {

flatbuffers::Offset<wire::ChatMessage> MessageWire::write(flatbuffers::FlatBufferBuilder& builder,
                                                          const chat::Message& message) {
    const auto [kind, audience] = AudienceWire::write(builder, message.audience);
    const auto name = builder.CreateString(message.name);
    const auto text = builder.CreateString(message.text);
    const wire::ChatSeal seal{message.seal.high, message.seal.low};
    return wire::CreateChatMessage(builder, static_cast<std::uint64_t>(message.id), kind, audience,
                                   static_cast<std::uint64_t>(message.from), name,
                                   message.sent_at_ms, text,
                                   message.seal == chat::Seal{} ? nullptr : &seal);
}

std::optional<chat::Message> MessageWire::read(const wire::ChatMessage& row) {
    const auto audience = AudienceWire::read(row);
    if (!audience || !chat::MessageText::is_valid(row.text()->string_view())) {
        return std::nullopt;
    }
    const auto* seal = row.seal();
    return chat::Message{.id = MessageId{row.id()},
                         .audience = *audience,
                         .from = PersonId{row.from()},
                         .name = row.name()->str(),
                         .sent_at_ms = row.sent_at_ms(),
                         .text = row.text()->str(),
                         .seal = seal == nullptr ? chat::Seal{}
                                                  : chat::Seal{seal->high(), seal->low()}};
}

}  // namespace vw::packets
