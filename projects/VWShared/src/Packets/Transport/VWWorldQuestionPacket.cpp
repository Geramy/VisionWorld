#include <VWShared/Packets/Transport/VWWorldQuestionPacket.hpp>

#include <VWSchemas/transport/WorldProof_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>

#include <algorithm>

namespace vw::packets {

std::optional<VWWorldQuestionPacket> VWWorldQuestionPacket::do_parse(ByteView payload) {
    const auto wire = StructPayload<wire::WorldQuestion>::read_exact(payload);
    if (!wire) {
        return std::nullopt;
    }
    WorldQuestion question;
    std::ranges::copy(*wire->random(), question.begin());
    return VWWorldQuestionPacket{question};
}

void VWWorldQuestionPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::WorldQuestion>::append(wire::WorldQuestion{question_}, out);
}

}  // namespace vw::packets
