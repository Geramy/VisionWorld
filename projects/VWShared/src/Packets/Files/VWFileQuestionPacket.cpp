#include <VWShared/Packets/Files/VWFileQuestionPacket.hpp>

#include "HashOf.hpp"

#include <VWSchemas/files/Files_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>

namespace vw::packets {

std::optional<VWFileQuestionPacket> VWFileQuestionPacket::do_parse(ByteView payload) {
    const auto read = StructPayload<wire::FileQuestion>::read_exact(payload);
    if (!read) {
        return std::nullopt;
    }
    return VWFileQuestionPacket{hash_of(*read), read->from()};
}

void VWFileQuestionPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::FileQuestion>::append({hash_, from_}, out);
}

}  // namespace vw::packets
