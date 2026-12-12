#include <VWShared/Packets/Chat/VWChatReadPacket.hpp>

#include <VWSchemas/chat/ChatRead_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>

namespace vw::packets {

std::optional<VWChatReadPacket> VWChatReadPacket::do_parse(ByteView payload) {
    const auto read = StructPayload<wire::ChatRead>::read_exact(payload);
    return read ? std::optional{VWChatReadPacket{MessageId{read->message()}}}
                : std::nullopt;
}

void VWChatReadPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::ChatRead>::append(
        wire::ChatRead{static_cast<std::uint64_t>(message_)}, out);
}

}  // namespace vw::packets
