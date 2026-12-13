#include <VWShared/Packets/Files/VWFileAnswerPacket.hpp>

#include "HashOf.hpp"

#include <VWSchemas/files/Files_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>

namespace vw::packets {

std::optional<VWFileAnswerPacket> VWFileAnswerPacket::do_parse(ByteView payload) {
    const auto read = StructPayload<wire::FileAnswer>::read_exact(payload);
    if (!read || read->state() > static_cast<std::uint32_t>(files::kLastFileState)) {
        return std::nullopt;
    }
    return VWFileAnswerPacket{hash_of(*read), static_cast<files::FileState>(read->state()), read->from()};
}

void VWFileAnswerPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::FileAnswer>::append({hash_, from_, static_cast<std::uint32_t>(state_)}, out);
}

}  // namespace vw::packets
