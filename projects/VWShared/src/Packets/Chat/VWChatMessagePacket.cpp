#include <VWShared/Packets/Chat/VWChatMessagePacket.hpp>

#include <VWShared/Packets/Chat/MessageWire.hpp>
#include <VWShared/Packets/Core/TablePayload.hpp>

namespace vw::packets {

std::optional<VWChatMessagePacket> VWChatMessagePacket::do_parse(ByteView payload) {
    const auto parsed = TablePayload<wire::ChatMessage>::parse(payload);
    auto message = parsed ? MessageWire::read(parsed->table()) : std::nullopt;
    return message ? std::optional{VWChatMessagePacket{*std::move(message)}} : std::nullopt;
}

void VWChatMessagePacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto root = MessageWire::write(builder, message_);
    TablePayload<wire::ChatMessage>::append(builder, root, out);
}

}  // namespace vw::packets
